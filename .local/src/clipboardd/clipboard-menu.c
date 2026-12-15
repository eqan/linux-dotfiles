#define _GNU_SOURCE
#include <gtk/gtk.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <glib/gstdio.h>
#include <sqlite3.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <time.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#define PAGE_SIZE 50
#define PREFETCH_ROWS 20
#define RENDER_BATCH_SIZE 10
#define PROTOCOL_VERSION "clipboard-picker-v2"

typedef struct {
    sqlite3_int64 id;
    gboolean image;
    gchar *preview;
    gint64 created;
    gint copy_count;
} ClipItem;

typedef struct {
    sqlite3_int64 id;
    gint copy_count;
    gint score;
    gint64 created;
} SearchHit;

typedef struct {
    GtkWidget *window;
    GtkWidget *search;
    GtkWidget *hint;
    GtkWidget *scroll;
    GtkWidget *list;
    GPtrArray *items;
    GHashTable *search_cache;
    GHashTable *token_cache;
    GMutex search_cache_lock;
    gchar *active_query;
    gchar *pending_query;
    gchar *db_path;
    gchar *thumb_dir;
    gchar *socket_path;
    gint next_offset;
    gint page_request;
    gboolean has_more;
    gboolean page_loading;
    gboolean navigation_mode;
    gboolean pending_g;
    gboolean thumb_worker_active;
    gboolean thumb_pending;
    guint render_idle;
    guint rendered_count;
    sqlite3_int64 restore_selected_id;
    gdouble restore_scroll_value;
    gboolean restore_position_pending;
    sqlite3_int64 append_anchor_id;
    sqlite3_int64 append_selected_id;
    gdouble append_anchor_offset;
    gdouble append_scroll_fallback;
    gboolean append_position_pending;
    guint search_timeout;
    guint pending_g_timeout;
    guint visibility_generation;
    gchar *result_status;
    GIOChannel *server_channel;
} App;

typedef struct {
    App *app;
    gint request_id;
    gint offset;
    gboolean initial;
    gchar *query;
} PageJob;

typedef struct {
    App *app;
    gint request_id;
    gint next_offset;
    gboolean has_more;
    gboolean initial;
    gchar *query;
    GPtrArray *items;
} PageResult;

typedef struct {
    App *app;
    gboolean changed;
    GArray *ids;
} ThumbJob;

static void set_hint_status(App *app, gchar *status);
static void refresh_list(App *app, gboolean preserve_position);
static GtkWidget *make_card(App *app, ClipItem *item);
static void clear_list_rows(App *app, gboolean preserve_position);
static void schedule_render_rows(App *app);
static void update_image_rows(App *app);
static void capture_append_position(App *app);
static void restore_append_position(App *app);
static void list_size_allocated(GtkWidget *widget, GtkAllocation *allocation, gpointer data);
static gboolean prepare_thumbnails(gpointer data);
static void fetch_page(App *app, gint offset, gboolean initial);

static void item_free(gpointer data) {
    ClipItem *item = data;
    if (!item) return;
    g_free(item->preview);
    g_free(item);
}

static gchar *database_path(void) {
    return g_build_filename(g_get_user_cache_dir(), "clipboard", "history.db", NULL);
}

static gboolean ensure_schema(sqlite3 *db) {
    const char *sql =
        "BEGIN IMMEDIATE;"
        "CREATE TABLE IF NOT EXISTS items("
        "id INTEGER PRIMARY KEY,created INTEGER NOT NULL,kind TEXT NOT NULL,"
        "mime TEXT NOT NULL,data BLOB NOT NULL,digest TEXT UNIQUE NOT NULL,"
        "copy_count INTEGER NOT NULL DEFAULT 1);";
    if (sqlite3_exec(db, sql, NULL, NULL, NULL) != SQLITE_OK) goto fail;

    gboolean has_copy_count = FALSE;
    sqlite3_stmt *columns = NULL;
    if (sqlite3_prepare_v2(db, "PRAGMA table_info(items)", -1, &columns, NULL) != SQLITE_OK)
        goto fail;
    while (sqlite3_step(columns) == SQLITE_ROW) {
        const unsigned char *name = sqlite3_column_text(columns, 1);
        if (name && strcmp((const char *)name, "copy_count") == 0) {
            has_copy_count = TRUE;
            break;
        }
    }
    sqlite3_finalize(columns);
    if (!has_copy_count && sqlite3_exec(db,
            "ALTER TABLE items ADD COLUMN copy_count INTEGER NOT NULL DEFAULT 1",
            NULL, NULL, NULL) != SQLITE_OK)
        goto fail;
    if (sqlite3_exec(db,
            "CREATE INDEX IF NOT EXISTS items_popularity ON items(copy_count DESC,created DESC,id DESC);"
            "CREATE INDEX IF NOT EXISTS items_recent ON items(created DESC,id DESC);"
            "COMMIT;", NULL, NULL, NULL) != SQLITE_OK)
        goto fail;
    return TRUE;
fail:
    sqlite3_exec(db, "ROLLBACK", NULL, NULL, NULL);
    return FALSE;
}

static gboolean blank_codepoint(gunichar c) {
    return g_unichar_isspace(c) || c == 0x2800 || c == 0xfeff ||
           (c >= 0x200b && c <= 0x200f) || (c >= 0x202a && c <= 0x202e) ||
           (c >= 0x2060 && c <= 0x206f);
}

static gboolean text_is_blank(const unsigned char *data, int length) {
    if (!data || length <= 0) return TRUE;
    gchar *valid = g_utf8_make_valid((const gchar *)data, length);
    gboolean blank = TRUE;
    for (const gchar *p = valid; *p; p = g_utf8_next_char(p)) {
        if (!blank_codepoint(g_utf8_get_char(p))) {
            blank = FALSE;
            break;
        }
    }
    g_free(valid);
    return blank;
}

static gchar *normalize_text(const gchar *data, gssize length) {
    gchar *valid = g_utf8_make_valid(data, length);
    gchar *folded = g_utf8_casefold(valid, -1);
    gchar *decomposed = g_utf8_normalize(folded, -1, G_NORMALIZE_NFKD);
    GString *out = g_string_sized_new(strlen(decomposed));
    for (const gchar *p = decomposed; *p; p = g_utf8_next_char(p)) {
        gunichar c = g_utf8_get_char(p);
        if (g_unichar_combining_class(c) == 0)
            g_string_append_unichar(out, c);
    }
    g_free(valid);
    g_free(folded);
    g_free(decomposed);
    return g_string_free(out, FALSE);
}

static gboolean word_char(gunichar c) {
    return c == '_' || g_unichar_isalnum(c);
}

static GPtrArray *query_terms(const gchar *query) {
    GPtrArray *terms = g_ptr_array_new_with_free_func(g_free);
    const gchar *p = query;
    while (*p) {
        while (*p && !word_char(g_utf8_get_char(p))) p = g_utf8_next_char(p);
        const gchar *start = p;
        while (*p && word_char(g_utf8_get_char(p))) p = g_utf8_next_char(p);
        if (p > start) {
            gchar *term = g_strndup(start, (gsize)(p - start));
            gboolean duplicate = FALSE;
            for (guint i = 0; i < terms->len; i++)
                if (strcmp(term, g_ptr_array_index(terms, i)) == 0) duplicate = TRUE;
            if (duplicate) g_free(term);
            else g_ptr_array_add(terms, term);
        }
    }
    return terms;
}

static GArray *codepoints(const gchar *text) {
    GArray *array = g_array_new(FALSE, FALSE, sizeof(gunichar));
    for (const gchar *p = text; *p; p = g_utf8_next_char(p)) {
        gunichar c = g_utf8_get_char(p);
        g_array_append_val(array, c);
    }
    return array;
}

static gint edit_distance_bounded(GArray *left, GArray *right, gint maximum) {
    gint n = (gint)left->len, m = (gint)right->len;
    if (ABS(n - m) > maximum || n > 256 || m > 256) return -1;
    gint *previous = g_new(gint, m + 1);
    gint *current = g_new(gint, m + 1);
    for (gint j = 0; j <= m; j++) previous[j] = j;
    for (gint i = 1; i <= n; i++) {
        for (gint j = 0; j <= m; j++) current[j] = maximum + 1;
        current[0] = i;
        gint start = MAX(1, i - maximum);
        gint end = MIN(m, i + maximum);
        gint row_min = current[0];
        for (gint j = start; j <= end; j++) {
            gunichar a = g_array_index(left, gunichar, i - 1);
            gunichar b = g_array_index(right, gunichar, j - 1);
            current[j] = MIN(MIN(current[j - 1] + 1, previous[j] + 1),
                             previous[j - 1] + (a != b));
            row_min = MIN(row_min, current[j]);
        }
        if (row_min > maximum) {
            g_free(previous);
            g_free(current);
            return -1;
        }
        gint *swap = previous;
        previous = current;
        current = swap;
    }
    gint distance = previous[m] <= maximum ? previous[m] : -1;
    g_free(previous);
    g_free(current);
    return distance;
}

static gint fuzzy_word_score(const gchar *needle, const gchar *word) {
    glong needle_length = g_utf8_strlen(needle, -1);
    glong word_length = g_utf8_strlen(word, -1);
    gint maximum = needle_length < 7 ? 1 : 2;
    if (!needle_length || !word_length || ABS(needle_length - word_length) > maximum)
        return G_MININT;
    GArray *n = codepoints(needle), *w = codepoints(word);
    if (!n->len || !w->len) {
        g_array_unref(n);
        g_array_unref(w);
        return G_MININT;
    }
    guint cursor = 0, first = 0, last = 0;
    gboolean subsequence = TRUE;
    for (guint i = 0; i < n->len; i++) {
        gunichar c = g_array_index(n, gunichar, i);
        guint j = cursor;
        while (j < w->len && g_array_index(w, gunichar, j) != c) j++;
        if (j == w->len) {
            subsequence = FALSE;
            break;
        }
        if (i == 0) first = j;
        last = j;
        cursor = j + 1;
    }
    gint score = G_MININT;
    if (subsequence) {
        score = 100 - (gint)(last - first + 1) - (gint)first * 2;
    } else if (n->len >= 3) {
        gint distance = edit_distance_bounded(n, w, n->len < 7 ? 1 : 2);
        if (distance >= 0) score = 60 - distance * 20;
    }
    g_array_unref(n);
    g_array_unref(w);
    return score;
}

static gboolean has_token_match(const gchar *text, const gchar *term,
                                gboolean *exact, gsize *position) {
    gsize term_len = strlen(term);
    for (const gchar *p = text; *p;) {
        if (!word_char(g_utf8_get_char(p))) {
            p = g_utf8_next_char(p);
            continue;
        }
        const gchar *start = p;
        while (*p && word_char(g_utf8_get_char(p))) p = g_utf8_next_char(p);
        gsize len = (gsize)(p - start);
        if (len >= term_len && memcmp(start, term, term_len) == 0) {
            *exact = len == term_len;
            *position = (gsize)(start - text);
            return TRUE;
        }
    }
    return FALSE;
}

static GHashTable *words_from_text(const gchar *text) {
    gsize text_len = strlen(text);
    GString *sample = g_string_new_len(text, MIN(text_len, (gsize)12000));
    if (text_len > 12000) {
        const gchar *tail = text + text_len - 2000;
        while ((*tail & 0xc0) == 0x80) tail++;
        g_string_append_c(sample, ' ');
        g_string_append(sample, tail);
    }
    GHashTable *words = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    for (const gchar *p = sample->str; *p;) {
        while (*p && !word_char(g_utf8_get_char(p))) p = g_utf8_next_char(p);
        const gchar *start = p;
        while (*p && word_char(g_utf8_get_char(p))) p = g_utf8_next_char(p);
        if (p > start) g_hash_table_add(words, g_strndup(start, (gsize)(p - start)));
    }
    g_string_free(sample, TRUE);
    return words;
}

static gint search_score(const gchar *text, const gchar *query, GPtrArray *terms,
                         GHashTable **word_cache) {
    const gchar *found = strstr(text, query);
    if (found) {
        gint score = 1000000 - (gint)MIN((gsize)(found - text), (gsize)100000);
        return score;
    }

    guint found_terms = 0, exact_terms = 0;
    gsize earliest = G_MAXSIZE;
    for (guint i = 0; i < terms->len; i++) {
        gboolean exact = FALSE;
        gsize position = 0;
        if (has_token_match(text, g_ptr_array_index(terms, i), &exact, &position)) {
            found_terms++;
            if (exact) exact_terms++;
            earliest = MIN(earliest, position);
        }
    }
    if (found_terms == terms->len && terms->len > 0) {
        gint score = 800000 + (gint)exact_terms * 1000 -
                     (gint)MIN(earliest, (gsize)100000);
        return score;
    }

    if (g_utf8_strlen(query, -1) < 3) {
        return G_MININT;
    }
    if (!*word_cache) *word_cache = words_from_text(text);
    gint total = 0;
    GHashTableIter iter;
    gpointer value;
    for (guint i = 0; i < terms->len; i++) {
        gint best = G_MININT;
        const gchar *term = g_ptr_array_index(terms, i);
        g_hash_table_iter_init(&iter, *word_cache);
        while (g_hash_table_iter_next(&iter, &value, NULL)) {
            gint score = fuzzy_word_score(term, value);
            if (score > best) best = score;
        }
        if (best == G_MININT) {
            total = G_MININT;
            break;
        }
        total += best;
    }
    return total == G_MININT ? G_MININT : 500000 + total;
}

static ClipItem *item_from_stmt(sqlite3_stmt *stmt) {
    const unsigned char *kind = sqlite3_column_text(stmt, 1);
    const void *data = sqlite3_column_blob(stmt, 3);
    int bytes = sqlite3_column_bytes(stmt, 3);
    if (kind && strcmp((const char *)kind, "text") == 0 && text_is_blank(data, bytes))
        return NULL;

    ClipItem *item = g_new0(ClipItem, 1);
    item->id = sqlite3_column_int64(stmt, 0);
    item->image = kind && strcmp((const char *)kind, "image") == 0;
    item->created = sqlite3_column_int64(stmt, 4);
    item->copy_count = sqlite3_column_int(stmt, 5);
    if (!item->image && data && bytes > 0) {
        gchar *valid = g_utf8_make_valid(data, bytes);
        glong chars = g_utf8_strlen(valid, -1);
        if (chars > 500) {
            const gchar *end = g_utf8_offset_to_pointer(valid, 500);
            item->preview = g_strndup(valid, end - valid);
        } else {
            item->preview = g_strdup(valid);
        }
        g_free(valid);
    } else if (!item->image) {
        item->preview = g_strdup("");
    }
    return item;
}

static gboolean request_cancelled(PageJob *job) {
    return g_atomic_int_get(&job->app->page_request) != job->request_id;
}

static GPtrArray *read_recent_page(PageJob *job, sqlite3 *db,
                                   gint *next_offset, gboolean *has_more) {
    GPtrArray *items = g_ptr_array_new_with_free_func(item_free);
    gint offset = job->offset;
    *has_more = TRUE;
    while (items->len < PAGE_SIZE) {
        if (request_cancelled(job)) break;
        sqlite3_stmt *stmt = NULL;
        const char *sql =
            "SELECT id,kind,mime,CASE WHEN kind='text' THEN data ELSE NULL END,created,copy_count FROM items "
            "ORDER BY created DESC,id DESC LIMIT ? OFFSET ?";
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) break;
        sqlite3_bind_int(stmt, 1, PAGE_SIZE);
        sqlite3_bind_int(stmt, 2, offset);
        gint batch = 0;
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            batch++;
            offset++;
            ClipItem *item = item_from_stmt(stmt);
            if (item) g_ptr_array_add(items, item);
            if (items->len >= PAGE_SIZE || request_cancelled(job)) break;
        }
        sqlite3_finalize(stmt);
        if (batch < PAGE_SIZE) {
            *has_more = FALSE;
            break;
        }
        if (items->len >= PAGE_SIZE) break;
    }
    *next_offset = offset;
    if (request_cancelled(job)) *has_more = FALSE;
    return items;
}

static gint compare_hits(gconstpointer a, gconstpointer b) {
    const SearchHit *left = *(SearchHit * const *)a;
    const SearchHit *right = *(SearchHit * const *)b;
    if (left->copy_count != right->copy_count)
        return left->copy_count > right->copy_count ? -1 : 1;
    if (left->score != right->score) return left->score > right->score ? -1 : 1;
    if (left->created != right->created) return left->created > right->created ? -1 : 1;
    if (left->id != right->id) return left->id > right->id ? -1 : 1;
    return 0;
}

static void search_hit_free(gpointer data) { g_free(data); }

static GPtrArray *read_search_page(PageJob *job, sqlite3 *db,
                                   gint *next_offset, gboolean *has_more) {
    gchar *query = normalize_text(job->query, -1);
    GPtrArray *terms = query_terms(query);
    GPtrArray *hits = g_ptr_array_new_with_free_func(search_hit_free);
    if (!terms->len) {
        g_ptr_array_unref(terms);
        g_free(query);
        *next_offset = job->offset;
        *has_more = FALSE;
        g_ptr_array_unref(hits);
        return g_ptr_array_new_with_free_func(item_free);
    }

    /*
     * Cache normalized searchable text for the lifetime of this picker daemon.
     * The history is capped at 300 rows, so this bounded in-memory index avoids
     * repeatedly normalizing every UTF-8 clipboard blob while the user types.
     */
    GHashTable *seen = g_hash_table_new_full(g_int64_hash, g_int64_equal, g_free, NULL);
    g_mutex_lock(&job->app->search_cache_lock);
    sqlite3_stmt *stmt = NULL;
    const char *sql =
        "SELECT id,kind,created,copy_count FROM items "
        "ORDER BY copy_count DESC,created DESC,id DESC";
    sqlite3_stmt *body = NULL;
    const char *body_sql = "SELECT data FROM items WHERE id=? AND kind='text'";
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK &&
        sqlite3_prepare_v2(db, body_sql, -1, &body, NULL) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            if (request_cancelled(job)) break;
            sqlite3_int64 id = sqlite3_column_int64(stmt, 0);
            const unsigned char *kind = sqlite3_column_text(stmt, 1);
            gint64 created = sqlite3_column_int64(stmt, 2);
            gint copy_count = sqlite3_column_int(stmt, 3);
            sqlite3_int64 *seen_id = g_new(sqlite3_int64, 1);
            *seen_id = id;
            g_hash_table_add(seen, seen_id);

            gchar *lookup_id = (gchar *)&id;
            const gchar *text = g_hash_table_lookup(job->app->search_cache, lookup_id);
            if (!text) {
                if (kind && strcmp((const char *)kind, "image") == 0) {
                    text = "image";
                } else {
                    sqlite3_reset(body);
                    sqlite3_clear_bindings(body);
                    sqlite3_bind_int64(body, 1, id);
                    if (sqlite3_step(body) == SQLITE_ROW) {
                        const unsigned char *blob = sqlite3_column_blob(body, 0);
                        gint bytes = sqlite3_column_bytes(body, 0);
                        text = blob && bytes > 0 && !text_is_blank(blob, bytes)
                            ? normalize_text((const gchar *)blob, bytes) : g_strdup("");
                    } else {
                        text = g_strdup("");
                    }
                }
                sqlite3_int64 *cache_id = g_new(sqlite3_int64, 1);
                *cache_id = id;
                gchar *owned_text = (kind && strcmp((const char *)kind, "image") == 0)
                    ? g_strdup("image") : (gchar *)text;
                g_hash_table_insert(job->app->search_cache, cache_id, owned_text);
                text = owned_text;
            }

            GHashTable *word_cache = g_hash_table_lookup(job->app->token_cache, &id);
            gint score = search_score(text, query, terms, &word_cache);
            if (word_cache && !g_hash_table_contains(job->app->token_cache, &id)) {
                sqlite3_int64 *token_id = g_new(sqlite3_int64, 1);
                *token_id = id;
                g_hash_table_insert(job->app->token_cache, token_id, word_cache);
            }
            if (score != G_MININT) {
                SearchHit *hit = g_new0(SearchHit, 1);
                hit->id = id;
                hit->score = score;
                hit->created = created;
                hit->copy_count = copy_count;
                g_ptr_array_add(hits, hit);
            }
        }
    }
    sqlite3_finalize(stmt);
    sqlite3_finalize(body);
    if (!request_cancelled(job)) {
        GHashTableIter cache_iter;
        gpointer cache_key;
        g_hash_table_iter_init(&cache_iter, job->app->search_cache);
        while (g_hash_table_iter_next(&cache_iter, &cache_key, NULL)) {
            if (!g_hash_table_contains(seen, cache_key))
                g_hash_table_iter_remove(&cache_iter);
        }
        g_hash_table_iter_init(&cache_iter, job->app->token_cache);
        while (g_hash_table_iter_next(&cache_iter, &cache_key, NULL)) {
            if (!g_hash_table_contains(seen, cache_key))
                g_hash_table_iter_remove(&cache_iter);
        }
    }
    g_mutex_unlock(&job->app->search_cache_lock);
    g_hash_table_unref(seen);
    g_ptr_array_unref(terms);
    g_free(query);
    if (request_cancelled(job)) {
        g_ptr_array_unref(hits);
        *next_offset = job->offset;
        *has_more = FALSE;
        return g_ptr_array_new_with_free_func(item_free);
    }

    g_ptr_array_sort(hits, compare_hits);
    gint start = MIN(job->offset, (gint)hits->len);
    gint end = MIN(start + PAGE_SIZE, (gint)hits->len);
    GPtrArray *items = g_ptr_array_new_with_free_func(item_free);
    sqlite3_stmt *by_id = NULL;
    const char *by_id_sql =
        "SELECT id,kind,mime,data,created,copy_count FROM items WHERE id=?";
    if (sqlite3_prepare_v2(db, by_id_sql, -1, &by_id, NULL) == SQLITE_OK) {
        for (gint i = start; i < end && !request_cancelled(job); i++) {
            SearchHit *hit = g_ptr_array_index(hits, i);
            sqlite3_reset(by_id);
            sqlite3_clear_bindings(by_id);
            sqlite3_bind_int64(by_id, 1, hit->id);
            if (sqlite3_step(by_id) == SQLITE_ROW) {
                ClipItem *item = item_from_stmt(by_id);
                if (item) g_ptr_array_add(items, item);
            }
        }
    }
    sqlite3_finalize(by_id);
    *next_offset = end;
    *has_more = end < (gint)hits->len;
    g_ptr_array_unref(hits);
    return items;
}

static gboolean page_complete(gpointer data) {
    PageResult *result = data;
    App *app = result->app;
    if (g_atomic_int_get(&app->page_request) == result->request_id &&
        g_strcmp0(result->query, app->active_query) == 0) {
        if (result->initial) {
            g_ptr_array_set_size(app->items, 0);
            clear_list_rows(app, FALSE);
        } else if (result->items->len > 0) {
            /* Keep the same visible history row while the next page is added. */
            capture_append_position(app);
        }
        for (guint i = 0; i < result->items->len; i++) {
            gpointer item = g_ptr_array_index(result->items, i);
            g_ptr_array_add(app->items, item);
            g_ptr_array_index(result->items, i) = NULL;
        }
        app->next_offset = result->next_offset;
        app->has_more = result->has_more;
        app->page_loading = FALSE;
        gtk_widget_set_sensitive(app->list, TRUE);
        gtk_widget_set_sensitive(app->search, TRUE);
        if (*result->query) {
            if (!app->items->len) set_hint_status(app, g_strdup("No matches"));
            else if (app->has_more)
                set_hint_status(app, g_strdup_printf("%u results • scroll for more", app->items->len));
            else
                set_hint_status(app, g_strdup_printf("%u result(s)", app->items->len));
        } else {
            set_hint_status(app, app->has_more ?
                g_strdup_printf("%u loaded", app->items->len) : g_strdup(""));
        }
        schedule_render_rows(app);
        g_idle_add(prepare_thumbnails, app);
    }
    g_ptr_array_unref(result->items);
    g_free(result->query);
    g_free(result);
    return G_SOURCE_REMOVE;
}

static gpointer page_worker(gpointer data) {
    PageJob *job = data;
    PageResult *result = g_new0(PageResult, 1);
    result->app = job->app;
    result->request_id = job->request_id;
    result->initial = job->initial;
    result->query = g_strdup(job->query);
    result->next_offset = job->offset;
    result->has_more = FALSE;

    sqlite3 *db = NULL;
    if (sqlite3_open_v2(job->app->db_path, &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL) == SQLITE_OK) {
        sqlite3_busy_timeout(db, 3000);
        if (ensure_schema(db)) {
            if (*job->query)
                result->items = read_search_page(job, db, &result->next_offset, &result->has_more);
            else
                result->items = read_recent_page(job, db, &result->next_offset, &result->has_more);
        }
        sqlite3_close(db);
    }
    if (!result->items) result->items = g_ptr_array_new_with_free_func(item_free);
    g_idle_add(page_complete, result);
    g_free(job->query);
    g_free(job);
    return NULL;
}

static void fetch_page(App *app, gint offset, gboolean initial) {
    if (app->page_loading && !initial) return;
    PageJob *job = g_new0(PageJob, 1);
    job->app = app;
    job->offset = offset;
    job->initial = initial;
    job->query = g_strdup(app->active_query);
    job->request_id = g_atomic_int_add(&app->page_request, 1) + 1;
    app->page_loading = TRUE;
    g_thread_unref(g_thread_new("clipboard-page", page_worker, job));
}

static gchar *thumbnail_path(App *app, sqlite3_int64 id) {
    return g_strdup_printf("%s/%" G_GINT64_FORMAT ".png", app->thumb_dir, (gint64)id);
}

static GdkPixbuf *thumbnail_from_blob(const void *blob, gsize length) {
    GdkPixbufLoader *loader = gdk_pixbuf_loader_new();
    GError *error = NULL;
    if (!gdk_pixbuf_loader_write(loader, blob, length, &error) ||
        !gdk_pixbuf_loader_close(loader, &error)) {
        g_clear_error(&error);
        g_object_unref(loader);
        return NULL;
    }
    GdkPixbuf *source = gdk_pixbuf_loader_get_pixbuf(loader);
    if (!source) {
        g_object_unref(loader);
        return NULL;
    }
    g_object_ref(source);
    gint width = gdk_pixbuf_get_width(source), height = gdk_pixbuf_get_height(source);
    gdouble scale = MIN(160.0 / width, 160.0 / height);
    GdkPixbuf *scaled = source;
    if (scale < 1.0) {
        scaled = gdk_pixbuf_scale_simple(source, MAX(1, (gint)(width * scale)),
                                         MAX(1, (gint)(height * scale)),
                                         GDK_INTERP_BILINEAR);
        g_object_unref(source);
    }
    g_object_unref(loader);
    return scaled;
}

static gboolean thumbnails_complete(gpointer data) {
    ThumbJob *job = data;
    App *app = job->app;
    app->thumb_worker_active = FALSE;
    if (job->changed && gtk_widget_get_visible(app->window)) update_image_rows(app);
    if (app->thumb_pending) g_idle_add(prepare_thumbnails, app);
    g_array_unref(job->ids);
    g_free(job);
    return G_SOURCE_REMOVE;
}

static gpointer thumbnails_worker(gpointer data) {
    ThumbJob *job = data;
    App *app = job->app;
    if (g_mkdir_with_parents(app->thumb_dir, 0700) == 0) chmod(app->thumb_dir, 0700);
    sqlite3 *db = NULL;
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_open_v2(app->db_path, &db, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
        sqlite3_prepare_v2(db, "SELECT data FROM items WHERE id=? AND kind='image'", -1,
                           &stmt, NULL) == SQLITE_OK) {
        for (guint i = 0; i < job->ids->len; i++) {
            sqlite3_int64 id = g_array_index(job->ids, sqlite3_int64, i);
            gchar *path = thumbnail_path(app, id);
            if (g_file_test(path, G_FILE_TEST_EXISTS)) {
                g_free(path);
                continue;
            }
            sqlite3_reset(stmt);
            sqlite3_clear_bindings(stmt);
            sqlite3_bind_int64(stmt, 1, id);
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                const void *blob = sqlite3_column_blob(stmt, 0);
                gsize length = (gsize)sqlite3_column_bytes(stmt, 0);
                GdkPixbuf *pixbuf = blob && length ? thumbnail_from_blob(blob, length) : NULL;
                if (pixbuf) {
                    gchar *tmp = g_strconcat(path, ".tmp", NULL);
                    GError *error = NULL;
                    if (gdk_pixbuf_save(pixbuf, tmp, "png", &error, NULL) &&
                        g_rename(tmp, path) == 0) {
                        chmod(path, 0600);
                        job->changed = TRUE;
                    }
                    g_clear_error(&error);
                    unlink(tmp);
                    g_free(tmp);
                    g_object_unref(pixbuf);
                }
            }
            g_free(path);
        }
    }
    sqlite3_finalize(stmt);
    if (db) sqlite3_close(db);
    g_idle_add(thumbnails_complete, job);
    return NULL;
}

static gboolean prepare_thumbnails(gpointer data) {
    App *app = data;
    if (app->thumb_worker_active) {
        app->thumb_pending = TRUE;
        return G_SOURCE_REMOVE;
    }
    app->thumb_worker_active = TRUE;
    app->thumb_pending = FALSE;
    ThumbJob *job = g_new0(ThumbJob, 1);
    job->app = app;
    job->ids = g_array_new(FALSE, FALSE, sizeof(sqlite3_int64));
    for (guint i = 0; i < app->items->len; i++) {
        ClipItem *item = g_ptr_array_index(app->items, i);
        if (item->image) g_array_append_val(job->ids, item->id);
    }
    g_thread_unref(g_thread_new("clipboard-thumbnails", thumbnails_worker, job));
    return G_SOURCE_REMOVE;
}

static void update_image_rows(App *app) {
    GList *rows = gtk_container_get_children(GTK_CONTAINER(app->list));
    for (GList *node = rows; node; node = node->next) {
        GtkListBoxRow *row = GTK_LIST_BOX_ROW(node->data);
        gint index = gtk_list_box_row_get_index(row);
        if (index < 0 || (guint)index >= app->items->len) continue;
        ClipItem *item = g_ptr_array_index(app->items, (guint)index);
        if (!item->image) continue;
        gchar *path = thumbnail_path(app, item->id);
        if (!g_file_test(path, G_FILE_TEST_EXISTS)) {
            g_free(path);
            continue;
        }
        GtkWidget *box = gtk_bin_get_child(GTK_BIN(row));
        GList *children = gtk_container_get_children(GTK_CONTAINER(box));
        GtkWidget *old_preview = children ? GTK_WIDGET(children->data) : NULL;
        if (old_preview && !GTK_IS_IMAGE(old_preview)) {
            GtkWidget *preview = gtk_image_new_from_file(path);
            gtk_container_remove(GTK_CONTAINER(box), old_preview);
            gtk_box_pack_start(GTK_BOX(box), preview, FALSE, FALSE, 0);
            gtk_box_reorder_child(GTK_BOX(box), preview, 0);
            gtk_widget_show_all(preview);
        }
        g_list_free(children);
        g_free(path);
    }
    g_list_free(rows);
}

static gboolean render_rows_idle(gpointer data) {
    App *app = data;
    app->render_idle = 0;
    guint end = MIN(app->rendered_count + RENDER_BATCH_SIZE, app->items->len);
    while (app->rendered_count < end) {
        ClipItem *item = g_ptr_array_index(app->items, app->rendered_count++);
        GtkWidget *row = make_card(app, item);
        gtk_container_add(GTK_CONTAINER(app->list), row);
        gtk_widget_show_all(row);
    }

    if (!gtk_list_box_get_selected_row(GTK_LIST_BOX(app->list)) && app->rendered_count &&
        !app->append_position_pending)
        gtk_list_box_select_row(GTK_LIST_BOX(app->list),
            gtk_list_box_get_row_at_index(GTK_LIST_BOX(app->list), 0));

    if (app->rendered_count < app->items->len) {
        app->render_idle = g_idle_add(render_rows_idle, app);
        return G_SOURCE_REMOVE;
    }

    GtkListBoxRow *to_select = NULL;
    if (app->restore_position_pending && app->restore_selected_id >= 0) {
        GList *children = gtk_container_get_children(GTK_CONTAINER(app->list));
        for (GList *node = children; node; node = node->next) {
            gint64 *id = g_object_get_data(G_OBJECT(node->data), "clipboard-item-id");
            if (id && *id == app->restore_selected_id) {
                to_select = GTK_LIST_BOX_ROW(node->data);
                break;
            }
        }
        g_list_free(children);
    }
    if (!to_select && app->rendered_count)
        to_select = gtk_list_box_get_row_at_index(GTK_LIST_BOX(app->list), 0);
    if (to_select) gtk_list_box_select_row(GTK_LIST_BOX(app->list), to_select);

    if (app->restore_position_pending) {
        GtkAdjustment *adjustment = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(app->scroll));
        gdouble max = MAX(gtk_adjustment_get_lower(adjustment),
                          gtk_adjustment_get_upper(adjustment) - gtk_adjustment_get_page_size(adjustment));
        gtk_adjustment_set_value(adjustment, MIN(app->restore_scroll_value, max));
        app->restore_position_pending = FALSE;
    }
    if (app->append_position_pending) gtk_widget_queue_resize(app->list);
    return G_SOURCE_REMOVE;
}

static void capture_append_position(App *app) {
    GtkAdjustment *adjustment = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(app->scroll));
    gdouble top = gtk_adjustment_get_value(adjustment);
    app->append_anchor_id = -1;
    app->append_selected_id = -1;
    app->append_anchor_offset = 0;
    app->append_scroll_fallback = top;
    app->append_position_pending = TRUE;

    GtkListBoxRow *selected = gtk_list_box_get_selected_row(GTK_LIST_BOX(app->list));
    if (selected) {
        gint64 *id = g_object_get_data(G_OBJECT(selected), "clipboard-item-id");
        if (id) app->append_selected_id = *id;
    }

    GList *children = gtk_container_get_children(GTK_CONTAINER(app->list));
    for (GList *node = children; node; node = node->next) {
        GtkWidget *row = GTK_WIDGET(node->data);
        gint x = 0, y = 0;
        if (!gtk_widget_translate_coordinates(row, app->list, 0, 0, &x, &y)) continue;
        if (y + gtk_widget_get_allocated_height(row) <= top) continue;

        gint64 *id = g_object_get_data(G_OBJECT(row), "clipboard-item-id");
        if (id) {
            app->append_anchor_id = *id;
            app->append_anchor_offset = top - y;
        }
        break;
    }
    g_list_free(children);
}

static void restore_append_position(App *app) {
    if (!app->append_position_pending) return;

    gdouble target = app->append_scroll_fallback;
    if (app->append_anchor_id >= 0) {
        GList *children = gtk_container_get_children(GTK_CONTAINER(app->list));
        for (GList *node = children; node; node = node->next) {
            GtkWidget *row = GTK_WIDGET(node->data);
            gint64 *id = g_object_get_data(G_OBJECT(row), "clipboard-item-id");
            if (!id || *id != app->append_anchor_id) continue;
            gint x = 0, y = 0;
            if (gtk_widget_translate_coordinates(row, app->list, 0, 0, &x, &y))
                target = y + app->append_anchor_offset;
            break;
        }
        g_list_free(children);
    }

    if (app->append_selected_id >= 0) {
        GList *children = gtk_container_get_children(GTK_CONTAINER(app->list));
        for (GList *node = children; node; node = node->next) {
            GtkWidget *row = GTK_WIDGET(node->data);
            gint64 *id = g_object_get_data(G_OBJECT(row), "clipboard-item-id");
            if (id && *id == app->append_selected_id) {
                gtk_list_box_select_row(GTK_LIST_BOX(app->list), GTK_LIST_BOX_ROW(row));
                break;
            }
        }
        g_list_free(children);
    }

    GtkAdjustment *adjustment = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(app->scroll));
    gdouble max = MAX(gtk_adjustment_get_lower(adjustment),
                      gtk_adjustment_get_upper(adjustment) - gtk_adjustment_get_page_size(adjustment));
    app->append_position_pending = FALSE;
    gtk_adjustment_set_value(adjustment, CLAMP(target, gtk_adjustment_get_lower(adjustment), max));
}

static void list_size_allocated(GtkWidget *widget, GtkAllocation *allocation, gpointer data) {
    (void)widget;
    (void)allocation;
    App *app = data;
    if (app->append_position_pending && !app->render_idle &&
        app->rendered_count >= app->items->len)
        restore_append_position(app);
}

static void clear_list_rows(App *app, gboolean preserve_position) {
    GtkAdjustment *adjustment = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(app->scroll));
    app->restore_scroll_value = preserve_position ? gtk_adjustment_get_value(adjustment) : 0;
    app->restore_selected_id = -1;
    GtkListBoxRow *selected = gtk_list_box_get_selected_row(GTK_LIST_BOX(app->list));
    if (preserve_position && selected) {
        gint64 *id = g_object_get_data(G_OBJECT(selected), "clipboard-item-id");
        if (id) app->restore_selected_id = *id;
    }
    app->restore_position_pending = TRUE;
    app->append_position_pending = FALSE;
    app->append_anchor_id = -1;
    app->append_selected_id = -1;
    if (app->render_idle) {
        g_source_remove(app->render_idle);
        app->render_idle = 0;
    }
    app->rendered_count = 0;
    GList *children = gtk_container_get_children(GTK_CONTAINER(app->list));
    for (GList *node = children; node; node = node->next)
        gtk_widget_destroy(GTK_WIDGET(node->data));
    g_list_free(children);
}

static void schedule_render_rows(App *app) {
    if (!app->render_idle && app->rendered_count < app->items->len)
        render_rows_idle(app);
    else if (!app->items->len) {
        app->restore_position_pending = FALSE;
        GtkAdjustment *adjustment = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(app->scroll));
        gtk_adjustment_set_value(adjustment, 0);
    }
}

static GtkWidget *make_card(App *app, ClipItem *item) {
    GtkWidget *row = gtk_list_box_row_new();
    gtk_widget_set_can_focus(row, FALSE);
    gint64 *id = g_new(gint64, 1);
    *id = item->id;
    g_object_set_data_full(G_OBJECT(row), "clipboard-item-id", id, g_free);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    if (item->image) {
        gchar *path = thumbnail_path(app, item->id);
        GtkWidget *preview = g_file_test(path, G_FILE_TEST_EXISTS)
            ? gtk_image_new_from_file(path) : gtk_label_new("[image]");
        gtk_box_pack_start(GTK_BOX(box), preview, FALSE, FALSE, 0);
        g_free(path);
    } else {
        GtkWidget *label = gtk_label_new(item->preview ? item->preview : "");
        gtk_label_set_xalign(GTK_LABEL(label), 0.0);
        gtk_label_set_line_wrap(GTK_LABEL(label), TRUE);
        gtk_label_set_line_wrap_mode(GTK_LABEL(label), PANGO_WRAP_WORD_CHAR);
        gtk_box_pack_start(GTK_BOX(box), label, TRUE, TRUE, 0);
    }
    gchar *count_text = g_strdup_printf("×%d", item->copy_count);
    GtkWidget *count = gtk_label_new(count_text);
    gtk_label_set_xalign(GTK_LABEL(count), 1.0);
    gtk_box_pack_end(GTK_BOX(box), count, FALSE, FALSE, 0);
    g_free(count_text);
    gtk_container_add(GTK_CONTAINER(row), box);
    return row;
}

static void refresh_list(App *app, gboolean preserve_position) {
    clear_list_rows(app, preserve_position);
    schedule_render_rows(app);
}

static void update_hint(App *app) {
    const gchar *controls = app->navigation_mode
        ? "VIM j/k move • Ctrl+h/k/j/l select • gg/G ends • Ctrl+d/u page • i search • Enter paste • Esc close"
        : "INSERT type to search • ↑↓ or Ctrl+h/k/j/l select • Ctrl+Space Vim • Enter paste • Esc close";
    gchar *text = app->result_status && *app->result_status
        ? g_strdup_printf("%s  •  %s", controls, app->result_status)
        : g_strdup(controls);
    gtk_label_set_text(GTK_LABEL(app->hint), text);
    g_free(text);
}

static void set_hint_status(App *app, gchar *status) {
    g_free(app->result_status);
    app->result_status = status;
    update_hint(app);
}

static gboolean focus_search(gpointer data) {
    App *app = data;
    if (gtk_widget_get_visible(app->window)) gtk_widget_grab_focus(app->search);
    return G_SOURCE_REMOVE;
}

static gboolean clear_pending_g(gpointer data) {
    App *app = data;
    app->pending_g = FALSE;
    app->pending_g_timeout = 0;
    return G_SOURCE_REMOVE;
}

static void select_index(App *app, gint index) {
    gint length = (gint)app->items->len;
    if (length <= 0) return;
    index = CLAMP(index, 0, length - 1);
    GtkListBoxRow *row = gtk_list_box_get_row_at_index(GTK_LIST_BOX(app->list), index);
    if (!row) return;
    gtk_list_box_select_row(GTK_LIST_BOX(app->list), row);
    GtkAllocation allocation;
    gtk_widget_get_allocation(GTK_WIDGET(row), &allocation);
    GtkAdjustment *adjustment = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(app->scroll));
    gdouble top = gtk_adjustment_get_value(adjustment);
    gdouble bottom = top + gtk_adjustment_get_page_size(adjustment);
    if (allocation.y < top) gtk_adjustment_set_value(adjustment, allocation.y);
    else if (allocation.y + allocation.height > bottom)
        gtk_adjustment_set_value(adjustment, allocation.y + allocation.height - gtk_adjustment_get_page_size(adjustment));
}

static void move_selection(App *app, gint delta) {
    if (!app->items->len) return;
    GtkListBoxRow *row = gtk_list_box_get_selected_row(GTK_LIST_BOX(app->list));
    gint index = row ? gtk_list_box_row_get_index(row) : (delta >= 0 ? 0 : (gint)app->items->len - 1);
    select_index(app, index + delta);
}

static gboolean move_selection_with_ctrl_vim_keys(App *app, GdkEventKey *event) {
    if (!(event->state & GDK_CONTROL_MASK) || !app->items->len)
        return FALSE;

    guint key = gdk_keyval_to_lower(event->keyval);
    if (key == GDK_KEY_h || key == GDK_KEY_k) {
        move_selection(app, -1);
        return TRUE;
    }
    if (key == GDK_KEY_j || key == GDK_KEY_l) {
        move_selection(app, 1);
        return TRUE;
    }
    return FALSE;
}

static void dismiss_picker(App *app) {
    app->visibility_generation++;
    g_atomic_int_add(&app->page_request, 1);
    app->page_loading = FALSE;
    if (app->search_timeout) {
        g_source_remove(app->search_timeout);
        app->search_timeout = 0;
    }
    g_clear_pointer(&app->pending_query, g_free);
    gtk_widget_hide(app->window);
    app->navigation_mode = FALSE;
    app->pending_g = FALSE;
    if (app->pending_g_timeout) {
        g_source_remove(app->pending_g_timeout);
        app->pending_g_timeout = 0;
    }
    update_hint(app);
}

static gboolean dismiss_if_current(gpointer data) {
    gpointer *values = data;
    App *app = values[0];
    guint generation = GPOINTER_TO_UINT(values[1]);
    if (generation == app->visibility_generation && gtk_widget_get_visible(app->window))
        dismiss_picker(app);
    g_free(values);
    return G_SOURCE_REMOVE;
}

static gboolean focus_lost(GtkWidget *widget, GdkEventFocus *event, gpointer data) {
    (void)widget;
    (void)event;
    App *app = data;
    gpointer *values = g_new(gpointer, 2);
    values[0] = app;
    values[1] = GUINT_TO_POINTER(app->visibility_generation);
    g_idle_add(dismiss_if_current, values);
    return FALSE;
}

static void show_picker(App *app) {
    app->visibility_generation++;
    g_atomic_int_add(&app->page_request, 1);
    app->page_loading = FALSE;
    app->navigation_mode = TRUE;
    app->pending_g = FALSE;
    set_hint_status(app, g_strdup(""));
    g_free(app->active_query);
    app->active_query = g_strdup("");
    g_clear_pointer(&app->pending_query, g_free);
    gtk_entry_set_text(GTK_ENTRY(app->search), "");
    if (app->search_timeout) {
        g_source_remove(app->search_timeout);
        app->search_timeout = 0;
    }
    g_ptr_array_set_size(app->items, 0);
    app->next_offset = 0;
    app->has_more = TRUE;
    refresh_list(app, FALSE);
    gtk_window_stick(GTK_WINDOW(app->window));
    gtk_widget_show_all(app->window);
    gtk_window_present(GTK_WINDOW(app->window));
    gtk_widget_grab_focus(app->search);
    g_idle_add(focus_search, app);
    fetch_page(app, 0, TRUE);
}

static void toggle_picker(App *app) {
    if (gtk_widget_get_visible(app->window)) dismiss_picker(app);
    else show_picker(app);
}

static void activate_row(App *app, GtkListBoxRow *row) {
    if (app->pending_query || app->search_timeout || app->page_loading) return;
    gint64 *id = g_object_get_data(G_OBJECT(row), "clipboard-item-id");
    if (!id) return;
    dismiss_picker(app);
    gchar *id_arg = g_strdup_printf("%" G_GINT64_FORMAT, *id);
    gchar *restore = g_build_filename(g_get_home_dir(), ".local", "bin", "clipboard-restore", NULL);
    gchar *argv[] = { restore, id_arg, NULL };
    GError *error = NULL;
    g_spawn_async(NULL, argv, NULL,
                  G_SPAWN_SEARCH_PATH | G_SPAWN_STDOUT_TO_DEV_NULL | G_SPAWN_STDERR_TO_DEV_NULL,
                  NULL, NULL, NULL, &error);
    g_clear_error(&error);
    g_free(restore);
    g_free(id_arg);
}

static void row_activated(GtkListBox *list, GtkListBoxRow *row, gpointer data) {
    (void)list;
    activate_row(data, row);
}

static gboolean type_into_search(App *app, GdkEventKey *event) {
    GdkModifierType blocked = GDK_CONTROL_MASK | GDK_MOD1_MASK | GDK_SUPER_MASK;
    if (event->state & blocked) return FALSE;
    const gchar *query = gtk_entry_get_text(GTK_ENTRY(app->search));
    if (event->keyval == GDK_KEY_BackSpace) {
        glong chars = g_utf8_strlen(query, -1);
        if (chars > 0) {
            const gchar *end = g_utf8_offset_to_pointer(query, chars - 1);
            gchar *shorter = g_strndup(query, end - query);
            gtk_entry_set_text(GTK_ENTRY(app->search), shorter);
            g_free(shorter);
            gtk_editable_set_position(GTK_EDITABLE(app->search), -1);
        }
        g_idle_add(focus_search, app);
        return TRUE;
    }
    gunichar c = gdk_keyval_to_unicode(event->keyval);
    if (!c || g_unichar_iscntrl(c)) return FALSE;
    gchar utf8[8] = {0};
    gint len = g_unichar_to_utf8(c, utf8);
    gchar *character = g_strndup(utf8, len);
    gchar *next = g_strconcat(query, character, NULL);
    g_free(character);
    gtk_entry_set_text(GTK_ENTRY(app->search), next);
    gtk_editable_set_position(GTK_EDITABLE(app->search), -1);
    g_free(next);
    g_idle_add(focus_search, app);
    return TRUE;
}

static gboolean keypress(GtkWidget *widget, GdkEventKey *event, gpointer data) {
    App *app = data;
    if ((event->keyval == GDK_KEY_space || event->keyval == GDK_KEY_KP_Space) &&
        (event->state & GDK_CONTROL_MASK)) {
        app->navigation_mode = !app->navigation_mode;
        app->pending_g = FALSE;
        update_hint(app);
        return TRUE;
    }
    if (event->keyval == GDK_KEY_Escape) {
        dismiss_picker(app);
        return TRUE;
    }
    if (event->keyval == GDK_KEY_Return || event->keyval == GDK_KEY_KP_Enter) {
        GtkListBoxRow *row = gtk_list_box_get_selected_row(GTK_LIST_BOX(app->list));
        if (!row && app->items->len) row = gtk_list_box_get_row_at_index(GTK_LIST_BOX(app->list), 0);
        if (row) activate_row(app, row);
        return TRUE;
    }
    if (event->keyval == GDK_KEY_Up || event->keyval == GDK_KEY_Down) {
        move_selection(app, event->keyval == GDK_KEY_Up ? -1 : 1);
        return TRUE;
    }
    if ((app->navigation_mode ||
         gtk_window_get_focus(GTK_WINDOW(app->window)) == app->search) &&
        move_selection_with_ctrl_vim_keys(app, event))
        return TRUE;
    if (app->navigation_mode) {
        if (event->state & GDK_CONTROL_MASK) {
            if (event->keyval == GDK_KEY_d || event->keyval == GDK_KEY_D)
                move_selection(app, MAX(1, (gint)app->items->len / 2));
            else if (event->keyval == GDK_KEY_u || event->keyval == GDK_KEY_U)
                move_selection(app, -MAX(1, (gint)app->items->len / 2));
            return TRUE;
        }
        if (event->keyval == GDK_KEY_j || event->keyval == GDK_KEY_J) {
            app->pending_g = FALSE;
            move_selection(app, 1);
        } else if (event->keyval == GDK_KEY_k || event->keyval == GDK_KEY_K) {
            app->pending_g = FALSE;
            move_selection(app, -1);
        } else if (event->keyval == GDK_KEY_g) {
            if (app->pending_g) {
                select_index(app, 0);
                app->pending_g = FALSE;
            } else {
                app->pending_g = TRUE;
                if (app->pending_g_timeout) g_source_remove(app->pending_g_timeout);
                app->pending_g_timeout = g_timeout_add(700, clear_pending_g, app);
            }
        } else if (event->keyval == GDK_KEY_G) {
            app->pending_g = FALSE;
            select_index(app, (gint)app->items->len - 1);
        } else if (event->keyval == GDK_KEY_i || event->keyval == GDK_KEY_I) {
            app->navigation_mode = FALSE;
            app->pending_g = FALSE;
            update_hint(app);
            g_idle_add(focus_search, app);
        } else {
            app->pending_g = FALSE;
        }
        return TRUE;
    }
    if (widget != app->search && gtk_window_get_focus(GTK_WINDOW(app->window)) != app->search &&
        type_into_search(app, event))
        return TRUE;
    return FALSE;
}

static void maybe_load_more(GtkAdjustment *adjustment, gpointer data) {
    App *app = data;
    if (app->page_loading || !app->has_more || !app->items->len ||
        app->render_idle || app->rendered_count < app->items->len ||
        app->restore_position_pending || app->append_position_pending)
        return;
    gdouble average_height = gtk_adjustment_get_upper(adjustment) / app->items->len;
    gdouble prefetch = MAX(120.0, average_height * PREFETCH_ROWS);
    if (gtk_adjustment_get_value(adjustment) + gtk_adjustment_get_page_size(adjustment) <
        gtk_adjustment_get_upper(adjustment) - prefetch)
        return;
    fetch_page(app, app->next_offset, FALSE);
}

static gboolean search_changed(gpointer data) {
    App *app = data;
    app->search_timeout = 0;
    gchar *query = g_utf8_casefold(gtk_entry_get_text(GTK_ENTRY(app->search)), -1);
    g_clear_pointer(&app->pending_query, g_free);
    if (g_strcmp0(query, app->active_query) == 0 && app->items->len) {
        gtk_widget_set_sensitive(app->list, TRUE);
        g_free(query);
        return G_SOURCE_REMOVE;
    }
    g_atomic_int_add(&app->page_request, 1);
    app->page_loading = FALSE;
    g_free(app->active_query);
    app->active_query = query;
    app->next_offset = 0;
    app->has_more = TRUE;
    if (*query) set_hint_status(app, g_strdup("Searching…"));
    else set_hint_status(app, g_strdup(""));
    gtk_widget_set_sensitive(app->list, TRUE);
    gtk_widget_set_sensitive(app->search, TRUE);
    fetch_page(app, 0, TRUE);
    return G_SOURCE_REMOVE;
}

static void queue_search(GtkEditable *editable, gpointer data) {
    (void)editable;
    App *app = data;
    gchar *query = g_utf8_casefold(gtk_entry_get_text(GTK_ENTRY(app->search)), -1);
    if (app->search_timeout) {
        g_source_remove(app->search_timeout);
        app->search_timeout = 0;
    }
    if (g_strcmp0(query, app->active_query) == 0 && app->items->len) {
        g_clear_pointer(&app->pending_query, g_free);
        gtk_widget_set_sensitive(app->list, TRUE);
        set_hint_status(app, g_strdup(""));
        g_free(query);
        return;
    }
    g_atomic_int_add(&app->page_request, 1);
    app->page_loading = FALSE;
    g_free(app->pending_query);
    app->pending_query = query;
    set_hint_status(app, g_strdup("Searching…"));
    app->search_timeout = g_timeout_add(140, search_changed, app);
}

static gboolean delete_event(GtkWidget *widget, GdkEvent *event, gpointer data) {
    (void)widget;
    (void)event;
    dismiss_picker(data);
    return TRUE;
}

static void create_window(App *app) {
    app->window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(app->window), "Clipboard");
    gtk_window_set_default_size(GTK_WINDOW(app->window), 720, 620);
    gtk_window_set_position(GTK_WINDOW(app->window), GTK_WIN_POS_CENTER);
    gtk_window_set_decorated(GTK_WINDOW(app->window), FALSE);
    gtk_window_set_keep_above(GTK_WINDOW(app->window), TRUE);
    gtk_window_set_skip_taskbar_hint(GTK_WINDOW(app->window), TRUE);
    gtk_window_set_skip_pager_hint(GTK_WINDOW(app->window), TRUE);
    gtk_window_set_accept_focus(GTK_WINDOW(app->window), TRUE);
    gtk_window_set_focus_on_map(GTK_WINDOW(app->window), TRUE);
    gtk_window_set_type_hint(GTK_WINDOW(app->window), GDK_WINDOW_TYPE_HINT_DIALOG);
    gtk_window_stick(GTK_WINDOW(app->window));
    g_signal_connect(app->window, "focus-out-event", G_CALLBACK(focus_lost), app);
    g_signal_connect(app->window, "key-press-event", G_CALLBACK(keypress), app);
    g_signal_connect(app->window, "delete-event", G_CALLBACK(delete_event), app);

    GtkCssProvider *css = gtk_css_provider_new();
    const gchar *style =
        "window { background:#1d2021; color:#ebdbb2; border:2px solid #458588; }"
        "entry { background:#282828; color:#ebdbb2; padding:10px; border:1px solid #d79921; }"
        "list { background:#1d2021; padding:4px; }"
        "row { background:#282828; border-bottom:1px solid #504945; padding:10px 12px; }"
        "row:nth-child(even) { background:#32302f; }"
        "row:hover, row:selected { background:#3c3836; border-left:3px solid #458588; }"
        "label { color:#ebdbb2; }";
    gtk_css_provider_load_from_data(css, style, -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
        GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(css);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(root), 10);
    gtk_container_add(GTK_CONTAINER(app->window), root);
    app->search = gtk_search_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->search), "Search clipboard…");
    g_signal_connect(app->search, "changed", G_CALLBACK(queue_search), app);
    g_signal_connect(app->search, "key-press-event", G_CALLBACK(keypress), app);
    gtk_box_pack_start(GTK_BOX(root), app->search, FALSE, FALSE, 0);
    app->hint = gtk_label_new("VIM  j/k move  gg first  G last  Ctrl+d/u page  i search  Ctrl+Space insert  Enter paste  Esc close");
    gtk_label_set_xalign(GTK_LABEL(app->hint), 0.0);
    gtk_box_pack_start(GTK_BOX(root), app->hint, FALSE, FALSE, 0);
    app->scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(app->scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    app->list = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(app->list), GTK_SELECTION_SINGLE);
    gtk_widget_set_can_focus(app->list, FALSE);
    g_signal_connect(app->list, "size-allocate", G_CALLBACK(list_size_allocated), app);
    gtk_list_box_set_activate_on_single_click(GTK_LIST_BOX(app->list), TRUE);
    g_signal_connect(app->list, "row-activated", G_CALLBACK(row_activated), app);
    g_signal_connect(app->list, "key-press-event", G_CALLBACK(keypress), app);
    gtk_container_add(GTK_CONTAINER(app->scroll), app->list);
    gtk_box_pack_start(GTK_BOX(root), app->scroll, TRUE, TRUE, 0);
    GtkAdjustment *adjustment = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(app->scroll));
    g_signal_connect(adjustment, "value-changed", G_CALLBACK(maybe_load_more), app);
    app->items = g_ptr_array_new_with_free_func(item_free);
}

static gchar *socket_path(void) {
    const gchar *override = g_getenv("CLIPBOARD_PICKER_SOCKET");
    if (override && *override) return g_strdup(override);
    return g_strdup_printf("/tmp/clipboard-picker-%u.sock", (guint)getuid());
}

static gboolean send_socket_command(const gchar *path, const gchar *command, gchar *reply, gsize size) {
    gint fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) return FALSE;
    struct sockaddr_un addr = { .sun_family = AF_UNIX };
    if (g_strlcpy(addr.sun_path, path, sizeof addr.sun_path) >= sizeof addr.sun_path ||
        connect(fd, (struct sockaddr *)&addr, sizeof addr) < 0) {
        close(fd);
        return FALSE;
    }
    gsize length = strlen(command), sent = 0;
    while (sent < length) {
        ssize_t count = write(fd, command + sent, length - sent);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) {
            close(fd);
            return FALSE;
        }
        sent += (gsize)count;
    }
    if (reply && size) {
        ssize_t count;
        gsize total = 0;
        while (total + 1 < size) {
            count = read(fd, reply + total, size - total - 1);
            if (count < 0 && errno == EINTR) continue;
            if (count <= 0) break;
            total += (gsize)count;
        }
        reply[total] = '\0';
    }
    close(fd);
    return TRUE;
}

static gboolean socket_request(GIOChannel *channel, GIOCondition condition, gpointer data) {
    (void)channel;
    App *app = data;
    if (condition & (G_IO_ERR | G_IO_HUP | G_IO_NVAL)) return G_SOURCE_CONTINUE;
    gint server = g_io_channel_unix_get_fd(app->server_channel);
    for (;;) {
        gint client = accept4(server, NULL, NULL, SOCK_CLOEXEC);
        if (client < 0) {
            if (errno == EINTR) continue;
            break;
        }
        gchar command[32] = {0};
        ssize_t got = read(client, command, sizeof command - 1);
        if (got > 0 && strcmp(command, "ping") == 0) {
            (void)write(client, PROTOCOL_VERSION, strlen(PROTOCOL_VERSION));
        } else if (got > 0 && strcmp(command, "hide") == 0) {
            dismiss_picker(app);
        } else if (got > 0 && strcmp(command, "toggle") == 0) {
            toggle_picker(app);
        } else if (got > 0) {
            show_picker(app);
        }
        close(client);
    }
    return G_SOURCE_CONTINUE;
}

static gboolean start_server(App *app) {
    gchar reply[64];
    if (send_socket_command(app->socket_path, "ping", reply, sizeof reply) &&
        strcmp(reply, PROTOCOL_VERSION) == 0)
        return FALSE;

    gint fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
    if (fd < 0) return FALSE;
    struct sockaddr_un addr = { .sun_family = AF_UNIX };
    if (g_strlcpy(addr.sun_path, app->socket_path, sizeof addr.sun_path) >= sizeof addr.sun_path) {
        close(fd);
        return FALSE;
    }
    (void)unlink(app->socket_path);
    mode_t old_mask = umask(0077);
    gint bind_result = bind(fd, (struct sockaddr *)&addr, sizeof addr);
    umask(old_mask);
    if (bind_result < 0 || listen(fd, 8) < 0) {
        close(fd);
        return FALSE;
    }
    chmod(app->socket_path, 0600);
    app->server_channel = g_io_channel_unix_new(fd);
    g_io_channel_set_close_on_unref(app->server_channel, TRUE);
    g_io_add_watch(app->server_channel, G_IO_IN | G_IO_ERR | G_IO_HUP,
                   socket_request, app);
    return TRUE;
}

static gboolean initialize_app(App *app) {
    g_mutex_init(&app->search_cache_lock);
    app->search_cache = g_hash_table_new_full(g_int64_hash, g_int64_equal, g_free, g_free);
    app->token_cache = g_hash_table_new_full(g_int64_hash, g_int64_equal, g_free,
                                               (GDestroyNotify)g_hash_table_unref);
    app->db_path = database_path();
    gchar *cache_dir = g_path_get_dirname(app->db_path);
    app->thumb_dir = g_build_filename(cache_dir, "thumbs", NULL);
    g_free(cache_dir);
    app->socket_path = socket_path();
    app->active_query = g_strdup("");
    app->result_status = g_strdup("");
    app->has_more = TRUE;
    gchar *directory = g_path_get_dirname(app->db_path);
    gint result = g_mkdir_with_parents(directory, 0700);
    g_free(directory);
    if (result != 0) return FALSE;
    return TRUE;
}

int main(int argc, char **argv) {
    gboolean daemon_mode = FALSE;
    gboolean show_arg = FALSE;
    for (gint i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--daemon") == 0) daemon_mode = TRUE;
        if (strcmp(argv[i], "--show") == 0) show_arg = TRUE;
    }

    App app = {0};
    if (!initialize_app(&app)) return 1;
    if (show_arg && send_socket_command(app.socket_path, "show", NULL, 0)) return 0;
    g_set_prgname("clipboard-menu");
    gdk_set_program_class("Clipboard-menu");
    if (!gtk_init_check(NULL, NULL)) return 1;
    if (!start_server(&app)) {
        if (!daemon_mode && !show_arg)
            (void)send_socket_command(app.socket_path, "toggle", NULL, 0);
        return 0;
    }

    create_window(&app);
    if (!daemon_mode || show_arg) show_picker(&app);
    else fetch_page(&app, 0, TRUE);
    gtk_main();

    if (app.server_channel) g_io_channel_unref(app.server_channel);
    unlink(app.socket_path);
    g_ptr_array_unref(app.items);
    g_hash_table_unref(app.search_cache);
    g_hash_table_unref(app.token_cache);
    g_mutex_clear(&app.search_cache_lock);
    g_free(app.db_path);
    g_free(app.thumb_dir);
    g_free(app.socket_path);
    g_free(app.active_query);
    g_free(app.pending_query);
    g_free(app.result_status);
    return 0;
}
