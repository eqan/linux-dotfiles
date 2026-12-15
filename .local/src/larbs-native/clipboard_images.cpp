#include <sqlite3.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

namespace fs = std::filesystem;

namespace {

std::string env_or(const char *key, const std::string &fallback) {
	const char *value = std::getenv(key);
	return value && *value ? value : fallback;
}

bool write_blob(const fs::path &path, const void *data, int size) {
	FILE *file = std::fopen(path.c_str(), "wb");
	if (!file) return false;
	const auto written = size > 0 ? std::fwrite(data, 1, static_cast<size_t>(size), file) : 0;
	const bool bytes_ok = size == 0 || written == static_cast<size_t>(size);
	const bool close_ok = std::fclose(file) == 0;
	return bytes_ok && close_ok;
}

int run_gallery(const std::vector<std::string> &files) {
	std::vector<char *> args;
	args.reserve(files.size() + 2);
	args.push_back(const_cast<char *>("nsxiv"));
	for (const auto &file : files) args.push_back(const_cast<char *>(file.c_str()));
	args.push_back(nullptr);
	execvp("nsxiv", args.data());
	std::cerr << "clipboard-images: could not launch nsxiv: " << std::strerror(errno) << '\n';
	return 127;
}

} // namespace

int main() {
	const auto home = env_or("HOME", ".");
	const auto cache = env_or("XDG_CACHE_HOME", home + "/.cache");
	const fs::path root = fs::path(cache) / "clipboard";
	const fs::path database = root / "history.db";
	std::error_code ec;
	if (!fs::is_directory(root, ec)) return 0;

	std::string pattern = (root / "clipboard-gallery-XXXXXX").string();
	std::vector<char> template_path(pattern.begin(), pattern.end());
	template_path.push_back('\0');
	char *created = mkdtemp(template_path.data());
	if (!created) {
		std::cerr << "clipboard-images: cannot create gallery directory: " << std::strerror(errno) << '\n';
		return 1;
	}
	const fs::path gallery(created);
	fs::permissions(gallery, fs::perms::owner_all, fs::perm_options::replace, ec);

	sqlite3 *db = nullptr;
	if (sqlite3_open_v2(database.c_str(), &db, SQLITE_OPEN_READONLY, nullptr) != SQLITE_OK) {
		if (db) sqlite3_close(db);
		fs::remove_all(gallery, ec);
		return 0;
	}
	sqlite3_busy_timeout(db, 200);
	sqlite3_stmt *statement = nullptr;
	const char *sql = "SELECT id,data FROM items WHERE kind='image' ORDER BY created DESC,id DESC";
	if (sqlite3_prepare_v2(db, sql, -1, &statement, nullptr) != SQLITE_OK) {
		std::cerr << "clipboard-images: " << sqlite3_errmsg(db) << '\n';
		sqlite3_close(db);
		fs::remove_all(gallery, ec);
		return 1;
	}

	std::vector<std::string> files;
	int status = SQLITE_OK;
	while ((status = sqlite3_step(statement)) == SQLITE_ROW) {
		const auto id = sqlite3_column_int64(statement, 0);
		const auto *blob = sqlite3_column_blob(statement, 1);
		const int size = sqlite3_column_bytes(statement, 1);
		char name[32];
		std::snprintf(name, sizeof name, "%06lld.png", static_cast<long long>(id));
		const auto output = gallery / name;
		if (!write_blob(output, blob, size)) {
			std::cerr << "clipboard-images: could not write image " << id << '\n';
			continue;
		}
		files.push_back(output.string());
	}
	sqlite3_finalize(statement);
	sqlite3_close(db);
	if (status != SQLITE_DONE) {
		std::cerr << "clipboard-images: could not read image history\n";
		fs::remove_all(gallery, ec);
		return 1;
	}
	if (files.empty()) {
		fs::remove_all(gallery, ec);
		return 0;
	}

	const pid_t child = fork();
	if (child < 0) {
		std::cerr << "clipboard-images: could not start gallery: " << std::strerror(errno) << '\n';
		fs::remove_all(gallery, ec);
		return 1;
	}
	if (child == 0) _exit(run_gallery(files));
	int child_status = 0;
	while (waitpid(child, &child_status, 0) < 0) {
		if (errno == EINTR) continue;
		std::cerr << "clipboard-images: could not wait for nsxiv: " << std::strerror(errno) << '\n';
		child_status = 1 << 8;
		break;
	}
	fs::remove_all(gallery, ec);
	if (WIFEXITED(child_status)) return WEXITSTATUS(child_status);
	if (WIFSIGNALED(child_status)) return 128 + WTERMSIG(child_status);
	return 1;
}
