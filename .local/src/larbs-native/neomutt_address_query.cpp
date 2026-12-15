#include <sqlite3.h>
#include <utf8proc.h>

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

namespace {

std::string env_or(const char *key, const std::string &fallback) {
	const char *value = std::getenv(key);
	return value && *value ? value : fallback;
}

std::string fold(std::string_view input) {
	utf8proc_uint8_t *output = nullptr;
	const auto size = utf8proc_map(
		reinterpret_cast<const utf8proc_uint8_t *>(input.data()),
		static_cast<utf8proc_ssize_t>(input.size()), &output,
		static_cast<utf8proc_option_t>(UTF8PROC_CASEFOLD | UTF8PROC_STABLE));
	if (size < 0 || !output) return std::string(input);
	std::string result(reinterpret_cast<char *>(output), static_cast<size_t>(size));
	std::free(output);
	return result;
}

size_t codepoints(std::string_view value) {
	size_t count = 0;
	for (utf8proc_ssize_t offset = 0; offset < static_cast<utf8proc_ssize_t>(value.size());) {
		utf8proc_int32_t codepoint = 0;
		const auto consumed = utf8proc_iterate(
			reinterpret_cast<const utf8proc_uint8_t *>(value.data() + offset),
			static_cast<utf8proc_ssize_t>(value.size()) - offset, &codepoint);
		if (consumed <= 0) return value.size();
		offset += consumed;
		++count;
	}
	return count;
}

bool is_space(utf8proc_int32_t codepoint) {
	const auto category = utf8proc_category(codepoint);
	return category == UTF8PROC_CATEGORY_ZS || category == UTF8PROC_CATEGORY_ZL ||
		category == UTF8PROC_CATEGORY_ZP || codepoint == '\t' || codepoint == '\n' ||
		codepoint == '\v' || codepoint == '\f' || codepoint == '\r' ||
		(codepoint >= 0x1c && codepoint <= 0x1f) || codepoint == 0x85;
}

bool word_prefix_match(std::string_view name, std::string_view query) {
	bool at_word_start = true;
	for (utf8proc_ssize_t offset = 0; offset < static_cast<utf8proc_ssize_t>(name.size());) {
		utf8proc_int32_t codepoint = 0;
		const auto consumed = utf8proc_iterate(
			reinterpret_cast<const utf8proc_uint8_t *>(name.data() + offset),
			static_cast<utf8proc_ssize_t>(name.size()) - offset, &codepoint);
		if (consumed <= 0) break;
		if (at_word_start && name.substr(static_cast<size_t>(offset)).starts_with(query)) return true;
		at_word_start = is_space(codepoint);
		offset += consumed;
	}
	return false;
}

struct Contact {
	std::string address;
	std::string name;
	std::string folded_address;
	std::string folded_name;
	std::string search;
	int communications = 0;
	sqlite3_int64 last_seen = 0;
	int rank = 0;
};

bool matches(Contact &contact, const std::string &query) {
	if (contact.folded_address == query || contact.folded_name == query) contact.rank = 0;
	else if (contact.folded_address.starts_with(query)) contact.rank = 1;
	else if (contact.folded_name.starts_with(query)) contact.rank = 2;
	else if (word_prefix_match(contact.folded_name, query)) contact.rank = 3;
	else {
		const auto at = contact.folded_address.find('@');
		const auto local = contact.folded_address.substr(0, at);
		if (local.find(query) != std::string::npos) contact.rank = 4;
		else if (contact.search.find(query) != std::string::npos) contact.rank = 5;
		else return false;
	}
	return true;
}

} // namespace

int main(int argc, char **argv) {
	std::string raw_query;
	for (int i = 1; i < argc; ++i) {
		if (!raw_query.empty()) raw_query.push_back(' ');
		raw_query += argv[i];
	}
	const auto query = fold(raw_query);
	if (codepoints(query) < 2) {
		std::cout << "Type at least two letters to search your recent contacts.\n";
		return 1;
	}

	const auto home = env_or("HOME", ".");
	const auto data_home = env_or("XDG_DATA_HOME", home + "/.local/share");
	const auto path = data_home + "/neomutt/contacts.sqlite";
	sqlite3 *db = nullptr;
	if (sqlite3_open_v2(path.c_str(), &db, SQLITE_OPEN_READONLY, nullptr) != SQLITE_OK) {
		if (db) sqlite3_close(db);
		std::cout << "Contact cache is being prepared; sync mail once, then try again.\n";
		return 1;
	}
	sqlite3_busy_timeout(db, 200);
	sqlite3_stmt *statement = nullptr;
	const char *sql = "SELECT address,name,communications,last_seen,search FROM contacts";
	if (sqlite3_prepare_v2(db, sql, -1, &statement, nullptr) != SQLITE_OK) {
		sqlite3_close(db);
		std::cout << "Contact cache is updating; try the address search again shortly.\n";
		return 1;
	}

	std::vector<Contact> matches_found;
	int status = SQLITE_OK;
	while ((status = sqlite3_step(statement)) == SQLITE_ROW) {
		const auto column_text = [statement](int column) {
			const auto *value = reinterpret_cast<const char *>(sqlite3_column_text(statement, column));
			return value ? std::string(value) : std::string();
		};
		Contact contact;
		contact.address = column_text(0);
		contact.name = column_text(1);
		contact.communications = sqlite3_column_int(statement, 2);
		contact.last_seen = sqlite3_column_int64(statement, 3);
		contact.search = column_text(4);
		contact.folded_address = fold(contact.address);
		contact.folded_name = fold(contact.name);
		if (matches(contact, query)) matches_found.push_back(std::move(contact));
	}
	sqlite3_finalize(statement);
	sqlite3_close(db);
	if (status != SQLITE_DONE) {
		std::cout << "Contact cache is updating; try the address search again shortly.\n";
		return 1;
	}
	std::sort(matches_found.begin(), matches_found.end(), [](const Contact &left, const Contact &right) {
		if (left.rank != right.rank) return left.rank < right.rank;
		if (left.communications != right.communications) return left.communications > right.communications;
		if (left.last_seen != right.last_seen) return left.last_seen > right.last_seen;
		if (left.folded_name != right.folded_name) return left.folded_name < right.folded_name;
		return left.folded_address < right.folded_address;
	});
	const auto count = std::min<size_t>(5, matches_found.size());
	std::cout << "Top " << count << " matching contacts (ranked by match, activity, recency):\n";
	for (size_t i = 0; i < count; ++i) {
		const auto &contact = matches_found[i];
		std::cout << contact.address << '\t' << contact.name << '\t'
			<< contact.communications << " exchanges\n";
	}
	return matches_found.empty() ? 1 : 0;
}
