// Runs the real archive code against files in an empty working directory.
// Every stage is a separate process, as the archive keeps its connection open.
#include "ayu/data/ayu_database.h"
#include "ayu/libs/sqlite/sqlite3.h"

#include <QtCore/QDir>

#include <cstdlib>

namespace {

constexpr auto kUser = ID(777);
constexpr auto kDialog = ID(-5);
constexpr auto kPath = "./tdata/ayudata.db";
constexpr auto kMarker = "./tdata/ayudata.damaged";
constexpr auto kManyRows = 60'000;
constexpr auto kPageSize = 4096;

void Require(bool condition, const char *what) {
	if (!condition) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		std::_Exit(1);
	}
}

struct Database {
	Database() {
		Require(sqlite3_open(kPath, &handle) == SQLITE_OK, "open");
	}
	~Database() {
		sqlite3_close(handle);
	}

	void run(const std::string &sql) {
		Require(
			sqlite3_exec(handle, sql.c_str(), nullptr, nullptr, nullptr)
				== SQLITE_OK,
			sql.c_str());
	}

	// All rows of the last column.
	std::string read(const std::string &sql) {
		auto statement = (sqlite3_stmt*)nullptr;
		Require(
			sqlite3_prepare_v2(handle, sql.c_str(), -1, &statement, nullptr)
				== SQLITE_OK,
			sql.c_str());
		auto result = std::string();
		while (sqlite3_step(statement) == SQLITE_ROW) {
			const auto last = sqlite3_column_count(statement) - 1;
			if (const auto text = sqlite3_column_text(statement, last)) {
				result += reinterpret_cast<const char*>(text);
			}
		}
		sqlite3_finalize(statement);
		return result;
	}

	sqlite3 *handle = nullptr;
};

[[nodiscard]] DeletedMessage Message(int id) {
	auto result = DeletedMessage();
	result.accountId = result.userId = kUser;
	result.dialogId = kDialog;
	result.messageId = id;
	result.text = "message " + std::to_string(id) + std::string(100, 'x');
	return result;
}

[[nodiscard]] bool Damaged() {
	auto result = false;
	AyuDatabase::checkForDamage([&] { result = true; });
	return result;
}

void Fill() {
	AyuDatabase::initialize();
	auto batch = std::vector<DeletedMessage>();
	for (auto i = 0; i != kManyRows; ++i) {
		batch.push_back(Message(i + 1));
	}
	AyuDatabase::addDeletedMessages(batch);
	AyuDatabase::addDeletedMessages(std::span(batch).first(100));

	auto edited = EditedMessage();
	edited.accountId = edited.userId = kUser;
	edited.dialogId = kDialog;
	edited.messageId = 1;
	edited.text = "before edit";
	AyuDatabase::addEditedMessage(edited);

	auto filter = RegexFilter();
	filter.id = { 'i', 'd' };
	filter.text = "spam";
	filter.enabled = true;
	filter.reversed = false;
	filter.caseInsensitive = true;
	AyuDatabase::addRegexFilter(filter);

	Database().run("PRAGMA wal_checkpoint(TRUNCATE)");
}

// Nothing is dropped by age and nothing is saved twice.
void CheckFilled() {
	AyuDatabase::initialize();
	Require(
		Database().read("SELECT count(*) FROM DeletedMessage")
			== std::to_string(kManyRows),
		"every deleted message is kept exactly once");
	Require(!Damaged(), "a healthy archive is not reported");
	Require(!QFile::exists(kMarker), "a healthy archive is not marked");
}

// The archive of the previous version has no index by message.
void DropIndex() {
	Database().run("DROP INDEX idx_deleted_message_userId_dialogId_messageId");
}

void CheckIndex() {
	AyuDatabase::initialize();
	const auto plan = Database().read(
		"EXPLAIN QUERY PLAN SELECT messageId FROM DeletedMessage "
		"WHERE userId = 777 AND dialogId = -5 AND messageId = 5");
	Require(
		plan.find("idx_deleted_message_userId_dialogId_messageId")
			!= std::string::npos,
		"one message is found by the index");
	Require(
		Database().read("SELECT count(*) FROM DeletedMessage")
			== std::to_string(kManyRows),
		"adding the index keeps the rows");
}

void Damage() {
	auto file = QFile(kPath);
	Require(file.open(QIODevice::ReadWrite), "open for damage");
	const auto pages = file.size() / kPageSize;
	const auto garbage = QByteArray(kPageSize, char(0xA5));
	for (auto page = pages / 2; page != pages / 2 + 3; ++page) {
		file.seek(page * kPageSize);
		file.write(garbage);
	}
}

void CheckDamageFound() {
	AyuDatabase::initialize();
	Require(Damaged(), "damage is reported");
	Require(QFile::exists(kMarker), "damage is marked");
}

// The app was closed in the middle of the repair.
void InterruptRepair() {
	const auto moved = QByteArray("./tdata/ayudata_1.db");
	for (const auto suffix : { "", "-wal", "-shm" }) {
		const auto from = QString(kPath) + suffix;
		if (!*suffix || QFile::exists(from)) {
			Require(
				QFile::rename(from, QString(moved) + suffix),
				"move for the interrupted repair");
		}
	}
	auto marker = QFile(kMarker);
	Require(marker.open(QIODevice::WriteOnly), "open the marker");
	marker.write(moved);
}

void CheckRepaired() {
	AyuDatabase::initialize();
	Require(!QFile::exists(kMarker), "the marker is removed");
	Require(!Damaged(), "the repaired archive is healthy");
	const auto rows = std::atoi(
		Database().read("SELECT count(*) FROM DeletedMessage").c_str());
	std::fprintf(stderr, "restored %d of %d\n", rows, kManyRows);
	Require(rows > kManyRows * 9 / 10, "most of the messages are restored");
	Require(AyuDatabase::getCount() == 1, "filters are restored");
	Require(
		AyuDatabase::hasRevisions(kUser, kUser, kDialog, 1),
		"edits are restored");
	Require(
		QDir("./tdata").entryList({ "ayudata_*.db" }).size() == 1,
		"the damaged file is kept");
	AyuDatabase::addDeletedMessage(Message(kManyRows + 1));
	Require(
		AyuDatabase::getDeletedMessages(
			kUser, kUser, kDialog, 0, kManyRows, 0, 10).size() == 1,
		"new messages are saved");
}

void CheckRepairedAgain() {
	AyuDatabase::initialize();
	Require(!QFile::exists(kMarker), "the marker is removed again");
	Require(!Damaged(), "the archive is healthy after both repairs");
	Require(
		std::atoi(Database().read(
			"SELECT count(*) FROM DeletedMessage").c_str())
			> kManyRows * 8 / 10,
		"an interrupted repair goes on");
	Require(AyuDatabase::getCount() == 1, "filters are restored again");
}

} // namespace

int main(int argc, char *argv[]) {
	const auto stages = std::vector<std::pair<std::string, void(*)()>>{
		{ "fill", Fill },
		{ "check-filled", CheckFilled },
		{ "drop-index", DropIndex },
		{ "check-index", CheckIndex },
		{ "damage", Damage },
		{ "check-damage-found", CheckDamageFound },
		{ "check-repaired", CheckRepaired },
		{ "damage-again", Damage },
		{ "check-found-again", CheckDamageFound },
		{ "interrupt-repair", InterruptRepair },
		{ "check-repaired-again", CheckRepairedAgain },
	};
	if (argc > 1) {
		for (const auto &[name, method] : stages) {
			if (name == argv[1]) {
				method();
				return 0;
			}
		}
		return 2;
	}
	Require(!QDir("./tdata").exists(), "run in an empty directory");
	QDir().mkdir("./tdata");
	for (const auto &[name, method] : stages) {
		std::fprintf(stderr, "== %s\n", name.c_str());
		const auto command = '"' + std::string(argv[0]) + "\" " + name;
		Require(std::system(command.c_str()) == 0, name.c_str());
	}
	std::puts("ayu_database_test: retention, index, damage, repair passed");
	return 0;
}
