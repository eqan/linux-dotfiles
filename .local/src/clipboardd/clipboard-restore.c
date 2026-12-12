#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <sqlite3.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static char *database_path(void) {
    const char *cache = getenv("XDG_CACHE_HOME");
    const char *home = getenv("HOME");
    if (cache && *cache) {
        char *path = NULL;
        if (asprintf(&path, "%s/clipboard/history.db", cache) < 0) return NULL;
        return path;
    }
    if (!home || !*home) return NULL;
    char *path = NULL;
    if (asprintf(&path, "%s/.cache/clipboard/history.db", home) < 0) return NULL;
    return path;
}

static int restore_clipboard(const char *target, const void *data, size_t length) {
    int pipefd[2];
    if (pipe(pipefd) < 0) return 0;
    pid_t child = fork();
    if (child < 0) {
        close(pipefd[0]);
        close(pipefd[1]);
        return 0;
    }
    if (child == 0) {
        close(pipefd[1]);
        if (dup2(pipefd[0], STDIN_FILENO) < 0) _exit(127);
        close(pipefd[0]);
        execlp("xclip", "xclip", "-selection", "clipboard", "-t", target, "-i", (char *)NULL);
        _exit(127);
    }
    close(pipefd[0]);
    const unsigned char *cursor = data;
    size_t remaining = length;
    int ok = 1;
    while (remaining) {
        ssize_t written = write(pipefd[1], cursor, remaining);
        if (written < 0 && errno == EINTR) continue;
        if (written <= 0) {
            ok = 0;
            break;
        }
        cursor += written;
        remaining -= (size_t)written;
    }
    close(pipefd[1]);
    int status = 0;
    while (waitpid(child, &status, 0) < 0) {
        if (errno != EINTR) return 0;
    }
    return ok && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static int paste_shortcut(void) {
    struct timespec delay = { .tv_sec = 0, .tv_nsec = 60000000 };
    while (nanosleep(&delay, &delay) < 0 && errno == EINTR) {}
    pid_t child = fork();
    if (child < 0) return 0;
    if (child == 0) {
        execlp("xdotool", "xdotool", "key", "--clearmodifiers", "ctrl+v", (char *)NULL);
        _exit(127);
    }
    int status = 0;
    while (waitpid(child, &status, 0) < 0)
        if (errno != EINTR) return 0;
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

int main(int argc, char **argv) {
    signal(SIGPIPE, SIG_IGN);
    if (argc != 2) return 2;
    char *end = NULL;
    errno = 0;
    long long id = strtoll(argv[1], &end, 10);
    if (errno || !end || *end || id < 1) return 2;

    char *path = database_path();
    if (!path) return 1;
    sqlite3 *db = NULL;
    if (sqlite3_open_v2(path, &db, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK) {
        free(path);
        if (db) sqlite3_close(db);
        return 1;
    }
    free(path);
    sqlite3_busy_timeout(db, 3000);
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, "SELECT kind,data FROM items WHERE id=?", -1, &stmt, NULL) != SQLITE_OK) {
        sqlite3_close(db);
        return 1;
    }
    sqlite3_bind_int64(stmt, 1, id);
    if (sqlite3_step(stmt) != SQLITE_ROW) {
        sqlite3_finalize(stmt);
        sqlite3_close(db);
        return 1;
    }
    const unsigned char *kind = sqlite3_column_text(stmt, 0);
    const void *blob = sqlite3_column_blob(stmt, 1);
    int bytes = sqlite3_column_bytes(stmt, 1);
    if (!kind || !blob || bytes <= 0) {
        sqlite3_finalize(stmt);
        sqlite3_close(db);
        return 1;
    }
    const char *target = strcmp((const char *)kind, "image") == 0
        ? "image/png" : "UTF8_STRING";
    int ok = restore_clipboard(target, blob, (size_t)bytes);
    sqlite3_finalize(stmt);
    sqlite3_close(db);
    if (!ok) return 1;
    (void)paste_shortcut();
    return 0;
}
