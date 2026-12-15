#include <gmime/gmime.h>
#include <sqlite3.h>
#include <utf8proc.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace {

constexpr size_t kMaxHeaderBytes = 256 * 1024;
constexpr size_t kBatchSize = 500;

const std::unordered_set<std::string> kIgnoredFolders = {
	"all mail", "bin", "clutter", "deleted", "deleted messages", "draft",
	"drafts", "important", "junk", "spam", "starred", "trash", "unwanted",
};

const std::regex kAutomatedLocal(
	R"(^(no[._+-]?reply|noreply|do[._+-]?not[._+-]?reply|donotreply|mailer[._+-]?daemon|postmaster|bounces?|auto(matic)?[._+-]?reply|notifications?|newsletters?|robot|daemon|alerts?)($|[+._-]))",
	std::regex::icase);
const std::regex kAutomatedName(
	R"((^|[^a-z0-9])(do not reply|no[- ]?reply|automated message|automatic response|newsletter|mailing list|notifications?)([^a-z0-9]|$))",
	std::regex::icase);
const std::regex kAliasAddress(R"(^[A-Za-z0-9.!#%&'*+/=?^_{}~-]+@[A-Za-z0-9.-]+$)");
GMimeParserOptions *g_parser_options = nullptr;

struct Paths {
	fs::path mail_root;
	fs::path database;
	fs::path lock;
	fs::path mutt_dir;
};

std::string env_or(const char *key, const std::string &fallback) {
	const char *value = std::getenv(key);
	return value && *value ? value : fallback;
}

Paths paths() {
	const auto home = env_or("HOME", ".");
	const fs::path data_home = env_or("XDG_DATA_HOME", home + "/.local/share");
	const fs::path state_home = env_or("XDG_STATE_HOME", home + "/.local/state");
	const fs::path config_home = env_or("XDG_CONFIG_HOME", home + "/.config");
	return {data_home / "mail", data_home / "neomutt" / "contacts.sqlite",
		state_home / "neomutt" / "address-index.lock", config_home / "mutt"};
}

std::string fold(std::string_view value) {
	utf8proc_uint8_t *output = nullptr;
	const auto size = utf8proc_map(
		reinterpret_cast<const utf8proc_uint8_t *>(value.data()),
		static_cast<utf8proc_ssize_t>(value.size()), &output,
		static_cast<utf8proc_option_t>(UTF8PROC_CASEFOLD | UTF8PROC_STABLE));
	if (size < 0 || !output) return std::string(value);
	std::string result(reinterpret_cast<char *>(output), static_cast<size_t>(size));
	std::free(output);
	return result;
}

std::string trim(std::string value) {
	const auto first = value.find_first_not_of(" \t\r\n\v\f");
	if (first == std::string::npos) return {};
	const auto last = value.find_last_not_of(" \t\r\n\v\f");
	return value.substr(first, last - first + 1);
}

std::string clean_name(const char *raw) {
	if (!raw || !*raw) return {};
	gchar *valid = g_utf8_make_valid(raw, -1);
	std::string result;
	size_t count = 0;
	for (const gchar *cursor = valid; *cursor && count < 160; cursor = g_utf8_next_char(cursor), ++count) {
		const gunichar character = g_utf8_get_char(cursor);
		const auto category = g_unichar_type(character);
		if (g_unichar_isspace(character) || category == G_UNICODE_CONTROL) {
			result.push_back(' ');
		} else {
			const gchar *next = g_utf8_next_char(cursor);
			result.append(cursor, static_cast<size_t>(next - cursor));
		}
	}
	g_free(valid);
	std::string compact;
	compact.reserve(result.size());
	bool pending_space = false;
	for (char c : result) {
		if (std::isspace(static_cast<unsigned char>(c))) {
			pending_space = !compact.empty();
		} else {
			if (pending_space) compact.push_back(' ');
			compact.push_back(c);
			pending_space = false;
		}
	}
	return compact;
}

std::string normalized_alias_prefix(const std::string &source) {
	utf8proc_uint8_t *ascii = nullptr;
	const auto size = utf8proc_map(
		reinterpret_cast<const utf8proc_uint8_t *>(source.data()),
		static_cast<utf8proc_ssize_t>(source.size()), &ascii,
		static_cast<utf8proc_option_t>(UTF8PROC_DECOMPOSE | UTF8PROC_COMPAT |
			UTF8PROC_CASEFOLD | UTF8PROC_STRIPMARK | UTF8PROC_STABLE));
	if (size < 0 || !ascii) return "contact";
	std::string words;
	words.reserve(static_cast<size_t>(size));
	bool in_word = false;
	for (utf8proc_ssize_t i = 0; i < size; ++i) {
		const unsigned char c = ascii[i];
		if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
			if (!in_word && !words.empty()) words.push_back(' ');
			words.push_back(static_cast<char>(c));
			in_word = true;
		} else {
			in_word = false;
		}
	}
	std::free(ascii);
	const auto space = words.find(' ');
	std::string prefix = words.substr(0, space);
	if (prefix.empty()) prefix = "contact";
	if (prefix.size() > 32) prefix.resize(32);
	return prefix;
}

std::string alias_key(const std::string &name, const std::string &address) {
	const auto at = address.find('@');
	const auto source = name.empty() ? address.substr(0, at) : name;
	const auto folded_address = fold(address);
	gchar *digest = g_compute_checksum_for_string(
		G_CHECKSUM_SHA256, folded_address.c_str(), static_cast<gssize>(folded_address.size()));
	const std::string suffix = digest ? std::string(digest, 8) : "00000000";
	g_free(digest);
	return normalized_alias_prefix(source) + "_" + suffix;
}

std::string quote_mutt_string(const std::string &value) {
	std::string compact;
	bool pending_space = false;
	for (const gchar *cursor = value.c_str(); *cursor;) {
		const gchar *next = g_utf8_next_char(cursor);
		const gunichar character = g_utf8_get_char(cursor);
		if (g_unichar_isspace(character) || g_unichar_type(character) == G_UNICODE_CONTROL) {
			pending_space = !compact.empty();
		} else {
			if (pending_space) compact.push_back(' ');
			compact.append(cursor, static_cast<size_t>(next - cursor));
			pending_space = false;
		}
		cursor = next;
	}
	std::string escaped;
	escaped.reserve(compact.size() + 8);
	for (char c : compact) {
		if (c == '\\' || c == '"') escaped.push_back('\\');
		escaped.push_back(c);
	}
	return '"' + escaped + '"';
}

class Database {
public:
	explicit Database(const fs::path &path) {
		std::error_code error;
		fs::create_directories(path.parent_path(), error);
		if (sqlite3_open(path.c_str(), &db_) != SQLITE_OK) {
			const std::string message = db_ ? sqlite3_errmsg(db_) : "could not allocate SQLite handle";
			if (db_) sqlite3_close(db_);
			db_ = nullptr;
			throw std::runtime_error(message);
		}
		sqlite3_busy_timeout(db_, 3000);
		exec("PRAGMA journal_mode=WAL");
		exec("PRAGMA synchronous=NORMAL");
		exec("PRAGMA foreign_keys=ON");
		exec(
			"CREATE TABLE IF NOT EXISTS messages ("
			"path TEXT PRIMARY KEY,mtime_ns INTEGER NOT NULL,size INTEGER NOT NULL,"
			"msg_key TEXT NOT NULL,seen INTEGER NOT NULL,virtual INTEGER NOT NULL DEFAULT 0) WITHOUT ROWID;"
			"CREATE TABLE IF NOT EXISTS addresses ("
			"path TEXT NOT NULL REFERENCES messages(path) ON DELETE CASCADE,"
			"address TEXT NOT NULL,name TEXT NOT NULL,role TEXT NOT NULL,"
			"PRIMARY KEY(path,address,role)) WITHOUT ROWID;"
			"CREATE INDEX IF NOT EXISTS addresses_by_address ON addresses(address);"
			"CREATE TABLE IF NOT EXISTS outgoing ("
			"msg_key TEXT NOT NULL,address TEXT NOT NULL,name TEXT NOT NULL,seen INTEGER NOT NULL,"
			"PRIMARY KEY(msg_key,address)) WITHOUT ROWID;"
			"CREATE INDEX IF NOT EXISTS outgoing_by_address ON outgoing(address);"
			"CREATE TABLE IF NOT EXISTS contacts ("
			"address TEXT PRIMARY KEY,name TEXT NOT NULL,communications INTEGER NOT NULL,"
			"last_seen INTEGER NOT NULL,search TEXT NOT NULL) WITHOUT ROWID;"
			"CREATE INDEX IF NOT EXISTS contacts_by_search ON contacts(search);");
	}
	~Database() { if (db_) sqlite3_close(db_); }
	Database(const Database &) = delete;
	Database &operator=(const Database &) = delete;
	sqlite3 *get() const { return db_; }
	void exec(const char *sql) const {
		char *error = nullptr;
		if (sqlite3_exec(db_, sql, nullptr, nullptr, &error) != SQLITE_OK) {
			const std::string message = error ? error : sqlite3_errmsg(db_);
			sqlite3_free(error);
			throw std::runtime_error(message);
		}
	}
private:
	sqlite3 *db_ = nullptr;
};

class Statement {
public:
	Statement(sqlite3 *db, const char *sql) {
		if (sqlite3_prepare_v2(db, sql, -1, &stmt_, nullptr) != SQLITE_OK)
			throw std::runtime_error(sqlite3_errmsg(db));
	}
	~Statement() { sqlite3_finalize(stmt_); }
	Statement(const Statement &) = delete;
	Statement &operator=(const Statement &) = delete;
	sqlite3_stmt *get() const { return stmt_; }
	void reset() const {
		sqlite3_reset(stmt_);
		sqlite3_clear_bindings(stmt_);
	}
private:
	sqlite3_stmt *stmt_ = nullptr;
};

void bind_text(sqlite3_stmt *stmt, int index, const std::string &value) {
	sqlite3_bind_text(stmt, index, value.c_str(), static_cast<int>(value.size()), SQLITE_TRANSIENT);
}

std::set<std::string> own_addresses() {
	const auto p = paths();
	std::vector<fs::path> files{p.mutt_dir / "muttrc"};
	std::error_code error;
	const fs::path accounts = p.mutt_dir / "accounts";
	if (fs::is_directory(accounts, error)) {
		for (fs::directory_iterator it(accounts, error), end; !error && it != end; it.increment(error)) {
			if (it->is_regular_file(error) && it->path().extension() == ".muttrc") files.push_back(it->path());
		}
	}
	std::sort(files.begin(), files.end());
	std::set<std::string> result;
	const std::regex from_setting(R"(^\s*set\s+from\s*=\s*["']?(.*?)["']?\s*$)", std::regex::icase);
	for (const auto &file : files) {
		std::ifstream input(file);
		std::string line;
		while (std::getline(input, line)) {
			std::smatch match;
			if (!std::regex_match(line, match, from_setting)) continue;
			std::string value = match[1].str();
			for (size_t position = 0; (position = value.find("\\\"", position)) != std::string::npos;)
				value.replace(position, 2, "\"");
			InternetAddressList *list = internet_address_list_parse(g_parser_options, value.c_str());
			if (!list) continue;
			for (int i = 0; i < internet_address_list_length(list); ++i) {
				InternetAddress *entry = internet_address_list_get_address(list, i);
				if (INTERNET_ADDRESS_IS_MAILBOX(entry)) {
					const char *raw = internet_address_mailbox_get_addr(INTERNET_ADDRESS_MAILBOX(entry));
					if (raw && std::strchr(raw, '@')) result.insert(fold(trim(raw)));
				}
			}
			g_object_unref(list);
		}
	}
	return result;
}

struct AddressRow {
	std::string address;
	std::string name;
	std::string role;
};

std::optional<std::pair<std::string, std::string>> accepted_address(
	const char *raw_address, const char *raw_name, const std::set<std::string> &own) {
	if (!raw_address) return std::nullopt;
	std::string address = trim(raw_address);
	while (!address.empty() && address.front() == '<') address.erase(address.begin());
	while (!address.empty() && address.back() == '>') address.pop_back();
	const std::string name = clean_name(raw_name);
	if (address.empty() || address.find('@') == std::string::npos ||
		address.find_first_of("\r\n\t") != std::string::npos) return std::nullopt;
	const auto folded = fold(address);
	const auto at = folded.find('@');
	const auto local = folded.substr(0, at);
	if (own.contains(folded) || std::regex_search(local, kAutomatedLocal) ||
		std::regex_search(fold(name), kAutomatedName)) return std::nullopt;
	return std::make_pair(folded, name);
}

void collect_addresses(InternetAddressList *list, const std::string &role,
	const std::set<std::string> &own, std::map<std::pair<std::string, std::string>, std::string> &found) {
	if (!list) return;
	for (int i = 0; i < internet_address_list_length(list); ++i) {
		InternetAddress *entry = internet_address_list_get_address(list, i);
		if (INTERNET_ADDRESS_IS_MAILBOX(entry)) {
			auto *mailbox = INTERNET_ADDRESS_MAILBOX(entry);
			auto accepted = accepted_address(internet_address_mailbox_get_addr(mailbox),
				internet_address_get_name(entry), own);
			if (!accepted) continue;
			auto key = std::make_pair(accepted->first, role);
			auto [position, inserted] = found.emplace(key, accepted->second);
			if (!inserted && position->second.empty() && !accepted->second.empty())
				position->second = accepted->second;
		} else if (INTERNET_ADDRESS_IS_GROUP(entry)) {
			collect_addresses(internet_address_group_get_members(INTERNET_ADDRESS_GROUP(entry)),
				role, own, found);
		}
	}
}

std::vector<AddressRow> extract_addresses(GMimeMessage *message, const std::set<std::string> &own) {
	std::map<std::pair<std::string, std::string>, std::string> found;
	const std::array<std::pair<GMimeAddressType, const char *>, 6> fields = {{
		{GMIME_ADDRESS_TYPE_FROM, "sender"}, {GMIME_ADDRESS_TYPE_SENDER, "sender"},
		{GMIME_ADDRESS_TYPE_REPLY_TO, "sender"}, {GMIME_ADDRESS_TYPE_TO, "recipient"},
		{GMIME_ADDRESS_TYPE_CC, "recipient"}, {GMIME_ADDRESS_TYPE_BCC, "recipient"},
	}};
	for (const auto &[type, role] : fields)
		collect_addresses(g_mime_message_get_addresses(message, type), role, own, found);
	std::vector<AddressRow> rows;
	rows.reserve(found.size());
	for (auto &[key, name] : found) rows.push_back({key.first, std::move(name), key.second});
	return rows;
}

struct ParsedMessage {
	std::string key;
	std::vector<AddressRow> addresses;
};

std::string header_block(std::istream &input) {
	std::string collected;
	collected.reserve(8192);
	std::array<char, 8192> buffer{};
	while (collected.size() < kMaxHeaderBytes && input) {
		const size_t remaining = kMaxHeaderBytes - collected.size();
		input.read(buffer.data(), static_cast<std::streamsize>(std::min(buffer.size(), remaining)));
		const auto count = static_cast<size_t>(input.gcount());
		if (!count) break;
		collected.append(buffer.data(), count);
		auto end = collected.find("\r\n\r\n");
		size_t separator = 4;
		if (end == std::string::npos) {
			end = collected.find("\n\n");
			separator = 2;
		}
		if (end != std::string::npos) {
			collected.resize(end + separator);
			break;
		}
	}
	if (collected.size() < 2 || collected.find("\n\n") == std::string::npos)
		collected += "\r\n\r\n";
	return collected;
}

ParsedMessage parse_message(std::string raw, const std::string &fallback,
	const std::set<std::string> &own) {
	GMimeStream *stream = g_mime_stream_mem_new_with_buffer(raw.data(), raw.size());
	GMimeParser *parser = g_mime_parser_new_with_stream(stream);
	g_mime_parser_set_format(parser, GMIME_FORMAT_MESSAGE);
	GMimeMessage *message = g_mime_parser_construct_message(parser, g_parser_options);
	ParsedMessage parsed;
	if (message) {
		const char *message_id = g_mime_message_get_message_id(message);
		if (message_id && *message_id) {
			parsed.key = trim(message_id);
			while (!parsed.key.empty() && parsed.key.front() == '<') parsed.key.erase(parsed.key.begin());
			while (!parsed.key.empty() && parsed.key.back() == '>') parsed.key.pop_back();
			parsed.key = fold(parsed.key);
		}
		parsed.addresses = extract_addresses(message, own);
		g_object_unref(message);
	}
	g_object_unref(parser);
	g_object_unref(stream);
	if (parsed.key.empty()) parsed.key = "path:" + fallback;
	return parsed;
}

std::string maildir_identity(const fs::path &mail_root, const fs::path &file) {
	const auto mailbox = file.parent_path().parent_path().lexically_relative(mail_root);
	std::string filename = file.filename().string();
	const auto marker = filename.rfind(":2,");
	if (marker != std::string::npos &&
		std::all_of(filename.begin() + static_cast<std::ptrdiff_t>(marker + 3), filename.end(),
			[](unsigned char c) { return std::isalpha(c) != 0; }))
		filename.resize(marker);
	return (mailbox / filename).generic_string();
}

bool ignored_directory(const fs::path &mail_root, const fs::path &directory) {
	const auto relative = directory.lexically_relative(mail_root);
	for (const auto &part : relative) {
		const auto name = part.string();
		const auto folded = fold(name);
		if ((!name.empty() && name.front() == '.') || folded == "tmp" || kIgnoredFolders.contains(folded))
			return true;
	}
	return false;
}

struct MailFile {
	fs::path full_path;
	std::string identity;
	int64_t mtime_ns = 0;
	int64_t size = 0;
};

template <typename Callback>
void for_each_maildir_file(const fs::path &mail_root, Callback &&callback) {
	std::error_code error;
	fs::recursive_directory_iterator iterator(mail_root, fs::directory_options::skip_permission_denied, error);
	const fs::recursive_directory_iterator end;
	for (; !error && iterator != end; iterator.increment(error)) {
		const auto entry_path = iterator->path();
		const auto status = iterator->symlink_status(error);
		if (error) { error.clear(); continue; }
		if (fs::is_directory(status)) {
			if (ignored_directory(mail_root, entry_path) ||
				entry_path.parent_path().filename() == "cur" ||
				entry_path.parent_path().filename() == "new")
				iterator.disable_recursion_pending();
			continue;
		}
		const auto parent_name = entry_path.parent_path().filename();
		if (parent_name != "cur" && parent_name != "new") continue;
		if (!fs::is_regular_file(status)) continue;
		const auto name = entry_path.filename().string();
		if (name.empty() || name.front() == '.') continue;
		struct stat info{};
		if (lstat(entry_path.c_str(), &info) != 0 || !S_ISREG(info.st_mode) || info.st_size <= 0) continue;
		callback(MailFile{entry_path, maildir_identity(mail_root, entry_path),
			static_cast<int64_t>(info.st_mtim.tv_sec) * 1000000000LL + info.st_mtim.tv_nsec,
			static_cast<int64_t>(info.st_size)});
	}
}

void insert_seen_batch(sqlite3 *db, const std::vector<std::string> &batch) {
	if (batch.empty()) return;
	if (sqlite3_exec(db, "BEGIN", nullptr, nullptr, nullptr) != SQLITE_OK)
		throw std::runtime_error(sqlite3_errmsg(db));
	try {
		Statement insert(db, "INSERT OR IGNORE INTO seen_paths(path) VALUES(?)");
		for (const auto &path : batch) {
			bind_text(insert.get(), 1, path);
			if (sqlite3_step(insert.get()) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db));
			insert.reset();
		}
		if (sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr) != SQLITE_OK)
			throw std::runtime_error(sqlite3_errmsg(db));
	} catch (...) {
		sqlite3_exec(db, "ROLLBACK", nullptr, nullptr, nullptr);
		throw;
	}
}

struct MessageUpdate {
	std::string path;
	int64_t mtime_ns = 0;
	int64_t size = 0;
	std::string key;
	int64_t seen = 0;
	std::vector<AddressRow> addresses;
};

void write_message_batch(sqlite3 *db, const std::vector<MessageUpdate> &batch) {
	if (batch.empty()) return;
	if (sqlite3_exec(db, "BEGIN", nullptr, nullptr, nullptr) != SQLITE_OK)
		throw std::runtime_error(sqlite3_errmsg(db));
	try {
		Statement upsert(db,
			"INSERT INTO messages(path,mtime_ns,size,msg_key,seen,virtual) VALUES(?,?,?,?,?,0) "
			"ON CONFLICT(path) DO UPDATE SET mtime_ns=excluded.mtime_ns,size=excluded.size,"
			"msg_key=excluded.msg_key,seen=excluded.seen,virtual=0");
		Statement remove(db, "DELETE FROM addresses WHERE path=?");
		Statement add(db, "INSERT OR IGNORE INTO addresses(path,address,name,role) VALUES(?,?,?,?)");
		for (const auto &message : batch) {
			bind_text(upsert.get(), 1, message.path);
			sqlite3_bind_int64(upsert.get(), 2, message.mtime_ns);
			sqlite3_bind_int64(upsert.get(), 3, message.size);
			bind_text(upsert.get(), 4, message.key);
			sqlite3_bind_int64(upsert.get(), 5, message.seen);
			if (sqlite3_step(upsert.get()) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db));
			upsert.reset();
			bind_text(remove.get(), 1, message.path);
			if (sqlite3_step(remove.get()) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db));
			remove.reset();
			for (const auto &address : message.addresses) {
				bind_text(add.get(), 1, message.path);
				bind_text(add.get(), 2, address.address);
				bind_text(add.get(), 3, address.name);
				bind_text(add.get(), 4, address.role);
				if (sqlite3_step(add.get()) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db));
				add.reset();
			}
		}
		if (sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr) != SQLITE_OK)
			throw std::runtime_error(sqlite3_errmsg(db));
	} catch (...) {
		sqlite3_exec(db, "ROLLBACK", nullptr, nullptr, nullptr);
		throw;
	}
}

void refresh_contacts(sqlite3 *db) {
	const char *query =
		"WITH interactions AS ("
		" SELECT a.address,a.name,m.msg_key,m.seen FROM addresses AS a JOIN messages AS m USING(path)"
		" UNION ALL SELECT address,name,msg_key,seen FROM outgoing),"
		"counts AS (SELECT address,COUNT(DISTINCT msg_key) AS communications,MAX(seen) AS last_seen"
		" FROM interactions GROUP BY address),"
		"names AS (SELECT address,name,ROW_NUMBER() OVER (PARTITION BY address"
		" ORDER BY COUNT(DISTINCT msg_key) DESC,length(name) DESC,name COLLATE NOCASE) AS rank"
		" FROM interactions WHERE name<>'' GROUP BY address,name)"
		" SELECT counts.address,COALESCE(names.name,''),counts.communications,counts.last_seen"
		" FROM counts LEFT JOIN names ON names.address=counts.address AND names.rank=1";
	Statement rows(db, query);
	struct Contact { std::string address, name; int communications; int64_t last_seen; };
	std::vector<Contact> contacts;
	int status = SQLITE_OK;
	while ((status = sqlite3_step(rows.get())) == SQLITE_ROW) {
		const auto text = [&rows](int column) {
			const auto *value = reinterpret_cast<const char *>(sqlite3_column_text(rows.get(), column));
			return value ? std::string(value) : std::string();
		};
		contacts.push_back({text(0), text(1), sqlite3_column_int(rows.get(), 2), sqlite3_column_int64(rows.get(), 3)});
	}
	if (status != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db));
	if (sqlite3_exec(db, "BEGIN", nullptr, nullptr, nullptr) != SQLITE_OK)
		throw std::runtime_error(sqlite3_errmsg(db));
	try {
		if (sqlite3_exec(db, "DELETE FROM contacts", nullptr, nullptr, nullptr) != SQLITE_OK)
			throw std::runtime_error(sqlite3_errmsg(db));
		Statement insert(db, "INSERT INTO contacts(address,name,communications,last_seen,search) VALUES(?,?,?,?,?)");
		for (const auto &contact : contacts) {
			bind_text(insert.get(), 1, contact.address);
			bind_text(insert.get(), 2, contact.name);
			sqlite3_bind_int(insert.get(), 3, contact.communications);
			sqlite3_bind_int64(insert.get(), 4, contact.last_seen);
			bind_text(insert.get(), 5, fold(contact.address + " " + contact.name));
			if (sqlite3_step(insert.get()) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db));
			insert.reset();
		}
		if (sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr) != SQLITE_OK)
			throw std::runtime_error(sqlite3_errmsg(db));
	} catch (...) {
		sqlite3_exec(db, "ROLLBACK", nullptr, nullptr, nullptr);
		throw;
	}
}

bool write_all(int fd, std::string_view data) {
	while (!data.empty()) {
		const auto written = write(fd, data.data(), data.size());
		if (written < 0) {
			if (errno == EINTR) continue;
			return false;
		}
		data.remove_prefix(static_cast<size_t>(written));
	}
	return true;
}

size_t write_contact_aliases(sqlite3 *db) {
	const auto p = paths();
	std::error_code error;
	fs::create_directories(p.mutt_dir, error);
	const fs::path destination = p.mutt_dir / "contacts.muttrc";
	const std::string temporary_template = (p.mutt_dir / ".contacts.muttrc.XXXXXX").string();
	std::vector<char> temp_name(temporary_template.begin(), temporary_template.end());
	temp_name.push_back('\0');
	const int fd = mkstemp(temp_name.data());
	if (fd < 0) throw std::runtime_error("cannot create NeoMutt alias file: " + std::string(std::strerror(errno)));
	if (fchmod(fd, 0600) != 0 || !write_all(fd, "# Generated from the header-only NeoMutt contact cache.\n")) {
		const int saved_errno = errno;
		close(fd);
		unlink(temp_name.data());
		throw std::runtime_error("cannot write NeoMutt aliases: " + std::string(std::strerror(saved_errno)));
	}

	Statement rows(db, "SELECT address,name FROM contacts ORDER BY communications DESC,last_seen DESC,name COLLATE NOCASE,address");
	std::unordered_set<std::string> seen;
	size_t count = 0;
	int status = SQLITE_OK;
	while ((status = sqlite3_step(rows.get())) == SQLITE_ROW) {
		const auto *raw_address = reinterpret_cast<const char *>(sqlite3_column_text(rows.get(), 0));
		const auto *raw_name = reinterpret_cast<const char *>(sqlite3_column_text(rows.get(), 1));
		const std::string address = trim(raw_address ? raw_address : "");
		const std::string name = raw_name ? raw_name : "";
		if (!std::regex_match(address, kAliasAddress)) continue;
		const std::string display_name = name.empty() ? "" : quote_mutt_string(name) + " ";
		const std::array<std::string, 2> keys = {alias_key(name, address), fold(address)};
		for (const auto &key : keys) {
			if (!seen.insert(key).second) continue;
			const std::string line = "alias " + key + " " + display_name + "<" + address + ">\n";
			if (!write_all(fd, line)) {
				const int saved_errno = errno;
				close(fd);
				unlink(temp_name.data());
				throw std::runtime_error("cannot write NeoMutt aliases: " + std::string(std::strerror(saved_errno)));
			}
			++count;
		}
	}
	for (const auto &address : own_addresses()) {
		if (!std::regex_match(address, kAliasAddress) || !seen.insert(address).second) continue;
		const std::string line = "alias " + address + " <" + address + ">\n";
		if (!write_all(fd, line)) {
			const int saved_errno = errno;
			close(fd);
			unlink(temp_name.data());
			throw std::runtime_error("cannot write NeoMutt aliases: " + std::string(std::strerror(saved_errno)));
		}
		++count;
	}
	if (status != SQLITE_DONE) {
		const int saved_errno = errno;
		close(fd);
		unlink(temp_name.data());
		throw std::runtime_error("cannot read NeoMutt contacts: " + std::string(sqlite3_errmsg(db)) +
			" (" + std::strerror(saved_errno) + ")");
	}
	const int sync_status = fsync(fd);
	const int close_status = close(fd);
	if (sync_status != 0 || close_status != 0 || rename(temp_name.data(), destination.c_str()) != 0) {
		const int saved_errno = errno;
		unlink(temp_name.data());
		throw std::runtime_error("cannot install NeoMutt aliases: " + std::string(std::strerror(saved_errno)));
	}
	return count;
}

bool mbsync_running() {
	std::error_code error;
	for (fs::directory_iterator it("/proc", error), end; !error && it != end; it.increment(error)) {
		const auto name = it->path().filename().string();
		if (name.empty() || !std::all_of(name.begin(), name.end(), [](unsigned char c) { return std::isdigit(c); }))
			continue;
		std::ifstream comm(it->path() / "comm");
		std::string process;
		if (std::getline(comm, process) && process == "mbsync") return true;
	}
	return false;
}

int run_index() {
	const auto p = paths();
	if (!fs::is_directory(p.mail_root)) {
		std::cout << "No local Maildir found; contact index was not changed.\n";
		return 0;
	}
	std::error_code error;
	fs::create_directories(p.lock.parent_path(), error);
	const int lock_fd = open(p.lock.c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0600);
	if (lock_fd < 0) throw std::runtime_error("cannot open index lock: " + std::string(std::strerror(errno)));
	if (flock(lock_fd, LOCK_EX | LOCK_NB) != 0) { close(lock_fd); return 0; }
	if (mbsync_running()) {
		std::cout << "Mail sync is still running; the next sync will refresh contacts.\n";
		close(lock_fd);
		return 0;
	}
	nice(19);

	Database database(p.database);
	sqlite3 *db = database.get();
	Statement old_rows(db, "SELECT path,mtime_ns,size FROM messages WHERE virtual=0");
	std::unordered_map<std::string, std::pair<int64_t, int64_t>> existing;
	int old_status = SQLITE_OK;
	while ((old_status = sqlite3_step(old_rows.get())) == SQLITE_ROW) {
		const auto *path = reinterpret_cast<const char *>(sqlite3_column_text(old_rows.get(), 0));
		if (path) existing.emplace(path, std::make_pair(sqlite3_column_int64(old_rows.get(), 1), sqlite3_column_int64(old_rows.get(), 2)));
	}
	if (old_status != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db));
	database.exec("CREATE TEMP TABLE IF NOT EXISTS seen_paths(path TEXT PRIMARY KEY) WITHOUT ROWID");
	database.exec("DELETE FROM seen_paths");
	const auto own = own_addresses();
	std::vector<std::string> seen_batch;
	std::vector<MessageUpdate> message_batch;
	seen_batch.reserve(kBatchSize);
	message_batch.reserve(kBatchSize);
	size_t parsed = 0, unchanged = 0;
	const auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
	for_each_maildir_file(p.mail_root, [&](const MailFile &file) {
		seen_batch.push_back(file.identity);
		auto old = existing.find(file.identity);
		if (old != existing.end() && old->second == std::make_pair(file.mtime_ns, file.size)) {
			++unchanged;
		} else {
			std::ifstream input(file.full_path, std::ios::binary);
			const auto raw = input ? header_block(input) : std::string("\r\n\r\n");
			auto message = parse_message(raw, file.identity, own);
			message_batch.push_back({file.identity, file.mtime_ns, file.size,
				std::move(message.key), static_cast<int64_t>(now), std::move(message.addresses)});
			++parsed;
		}
		if (message_batch.size() >= kBatchSize) {
			write_message_batch(db, message_batch);
			message_batch.clear();
		}
		if (seen_batch.size() >= kBatchSize) {
			insert_seen_batch(db, seen_batch);
			seen_batch.clear();
		}
	});
	write_message_batch(db, message_batch);
	insert_seen_batch(db, seen_batch);
	database.exec("DELETE FROM messages WHERE virtual=0 AND path NOT IN (SELECT path FROM seen_paths)");
	refresh_contacts(db);
	const auto alias_count = write_contact_aliases(db);
	Statement totals(db, "SELECT COUNT(*),(SELECT COUNT(*) FROM contacts) FROM messages WHERE virtual=0");
	if (sqlite3_step(totals.get()) != SQLITE_ROW) throw std::runtime_error(sqlite3_errmsg(db));
	const auto total_messages = sqlite3_column_int64(totals.get(), 0);
	const auto total_contacts = sqlite3_column_int64(totals.get(), 1);
	std::cout << "Contact cache refreshed: " << total_contacts << " eligible contacts from "
		<< total_messages << " Maildir headers (" << parsed << " changed, " << unchanged
		<< " unchanged); " << alias_count
		<< " NeoMutt aliases refreshed; message bodies were not read or stored.\n";
	close(lock_fd);
	return 0;
}

int record_sent() {
	const auto raw = header_block(std::cin);
	const auto own = own_addresses();
	const auto message = parse_message(raw, "sent", own);
	std::vector<AddressRow> recipients;
	for (const auto &address : message.addresses)
		if (address.role == "recipient") recipients.push_back(address);
	if (recipients.empty()) return 0;
	std::string key = message.key;
	if (key.starts_with("path:")) {
		gchar *uuid = g_uuid_string_random();
		key = "sent:" + std::string(uuid ? uuid : "unknown");
		g_free(uuid);
	}
	const auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
	const auto p = paths();
	Database database(p.database);
	sqlite3 *db = database.get();
	if (sqlite3_exec(db, "BEGIN", nullptr, nullptr, nullptr) != SQLITE_OK)
		throw std::runtime_error(sqlite3_errmsg(db));
	try {
		Statement add_outgoing(db, "INSERT OR IGNORE INTO outgoing(msg_key,address,name,seen) VALUES(?,?,?,?)");
		Statement update_contact(db,
			"INSERT INTO contacts(address,name,communications,last_seen,search) VALUES(?,?,1,?,?) "
			"ON CONFLICT(address) DO UPDATE SET name=CASE WHEN excluded.name<>'' THEN excluded.name ELSE contacts.name END,"
			"communications=contacts.communications+1,last_seen=MAX(contacts.last_seen,excluded.last_seen),search=excluded.search");
		for (const auto &recipient : recipients) {
			bind_text(add_outgoing.get(), 1, key);
			bind_text(add_outgoing.get(), 2, recipient.address);
			bind_text(add_outgoing.get(), 3, recipient.name);
			sqlite3_bind_int64(add_outgoing.get(), 4, now);
			if (sqlite3_step(add_outgoing.get()) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db));
			const bool inserted = sqlite3_changes(db) != 0;
			add_outgoing.reset();
			if (!inserted) continue;
			bind_text(update_contact.get(), 1, recipient.address);
			bind_text(update_contact.get(), 2, recipient.name);
			sqlite3_bind_int64(update_contact.get(), 3, now);
			bind_text(update_contact.get(), 4, fold(recipient.address + " " + recipient.name));
			if (sqlite3_step(update_contact.get()) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db));
			update_contact.reset();
		}
		if (sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr) != SQLITE_OK)
			throw std::runtime_error(sqlite3_errmsg(db));
	} catch (...) {
		sqlite3_exec(db, "ROLLBACK", nullptr, nullptr, nullptr);
		throw;
	}
	write_contact_aliases(db);
	return 0;
}

size_t export_aliases() {
	const auto p = paths();
	Database database(p.database);
	const auto count = write_contact_aliases(database.get());
	std::cout << "Refreshed " << count << " NeoMutt contact aliases.\n";
	return count;
}

int schedule_index(unsigned delay) {
	const pid_t child = fork();
	if (child < 0) throw std::runtime_error("could not start background index: " + std::string(std::strerror(errno)));
	if (child > 0) return 0;
	setsid();
	const auto p = paths();
	std::error_code error;
	fs::create_directories(p.lock.parent_path(), error);
	const auto log_path = p.lock.parent_path() / "address-index.log";
	const int log_fd = open(log_path.c_str(), O_CREAT | O_WRONLY | O_APPEND | O_CLOEXEC, 0600);
	const int null_fd = open("/dev/null", O_RDONLY | O_CLOEXEC);
	if (null_fd >= 0) { dup2(null_fd, STDIN_FILENO); close(null_fd); }
	if (log_fd >= 0) { dup2(log_fd, STDOUT_FILENO); dup2(log_fd, STDERR_FILENO); close(log_fd); }
	if (delay) sleep(delay);
	std::array<char, 4096> executable{};
	const auto length = readlink("/proc/self/exe", executable.data(), executable.size() - 1);
	if (length <= 0) _exit(127);
	executable[static_cast<size_t>(length)] = '\0';
	execlp("ionice", "ionice", "-c", "3", "nice", "-n", "19",
		executable.data(), "--run", static_cast<char *>(nullptr));
	std::perror("mail-address-index: could not run ionice");
	_exit(127);
}

int main_entry(int argc, char **argv) {
	if (argc != 2) {
		std::cerr << "Usage: " << fs::path(argv[0]).filename().string()
			<< " --background|--run|--record-sent|--write-aliases|--background-after-send\n";
		return 2;
	}
	const std::string option = argv[1];
	if (option == "--background") return schedule_index(0);
	if (option == "--background-after-send") return schedule_index(3);
	if (option == "--run") return run_index();
	if (option == "--record-sent") return record_sent();
	if (option == "--write-aliases") { export_aliases(); return 0; }
	std::cerr << "Usage: " << fs::path(argv[0]).filename().string()
		<< " --background|--run|--record-sent|--write-aliases|--background-after-send\n";
	return 2;
}

} // namespace

int main(int argc, char **argv) {
	g_mime_init();
	g_parser_options = g_mime_parser_options_new();
	try {
		const int status = main_entry(argc, argv);
		g_mime_parser_options_free(g_parser_options);
		g_mime_shutdown();
		return status;
	} catch (const std::exception &error) {
		std::cerr << "mail-address-index: " << error.what() << '\n';
		g_mime_parser_options_free(g_parser_options);
		g_mime_shutdown();
		return 1;
	}
}
