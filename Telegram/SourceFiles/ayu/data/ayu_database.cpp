// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "ayu/data/ayu_database.h"

#include "ayu/data/archive_owner.h"
#include "ayu/data/entities.h"
#include "ayu/libs/sqlite/sqlite3.h"
#include "base/unixtime.h"
#include "data/data_peer_id.h"

#include <algorithm>
#include <limits>
#include <mutex>

using namespace sqlite_orm;

const auto kDatabasePath = "./tdata/ayudata.db";

// Left by the background check, the archive is rebuilt on the next launch,
// before the long-lived connection to it is opened. Holds the new path of the
// damaged file while the readable rows are copied from it.
const auto kDamagedMarkerPath = "./tdata/ayudata.damaged";

auto MakeArchiveStorage(const std::string &path) {
	return make_storage(
	path,
	make_table<SchemaVersion>(
		"SchemaVersion",
		make_column("id", &SchemaVersion::id, primary_key()),
		make_column("version", &SchemaVersion::version)
	),
	make_index("idx_deleted_message_userId_dialogId_topicId_messageId",
			   column<DeletedMessage>(&DeletedMessage::userId),
			   column<DeletedMessage>(&DeletedMessage::dialogId),
			   column<DeletedMessage>(&DeletedMessage::topicId),
			   column<DeletedMessage>(&DeletedMessage::messageId)),
	make_index("idx_deleted_message_userId_dialogId_messageId",
			   column<DeletedMessage>(&DeletedMessage::userId),
			   column<DeletedMessage>(&DeletedMessage::dialogId),
			   column<DeletedMessage>(&DeletedMessage::messageId)),
	make_index("idx_edited_message_userId_dialogId_messageId",
			   column<EditedMessage>(&EditedMessage::userId),
			   column<EditedMessage>(&EditedMessage::dialogId),
			   column<EditedMessage>(&EditedMessage::messageId)),
	make_table<DeletedMessage>(
		"DeletedMessage",
		make_column("fakeId", &DeletedMessage::fakeId, primary_key().autoincrement()),
		make_column("accountId", &DeletedMessage::accountId, default_value(0)),
		make_column("userId", &DeletedMessage::userId),
		make_column("dialogId", &DeletedMessage::dialogId),
		make_column("groupedId", &DeletedMessage::groupedId),
		make_column("peerId", &DeletedMessage::peerId),
		make_column("fromId", &DeletedMessage::fromId),
		make_column("topicId", &DeletedMessage::topicId),
		make_column("messageId", &DeletedMessage::messageId),
		make_column("date", &DeletedMessage::date),
		make_column("flags", &DeletedMessage::flags),
		make_column("editDate", &DeletedMessage::editDate),
		make_column("views", &DeletedMessage::views),
		make_column("fwdFlags", &DeletedMessage::fwdFlags),
		make_column("fwdFromId", &DeletedMessage::fwdFromId),
		make_column("fwdName", &DeletedMessage::fwdName),
		make_column("fwdDate", &DeletedMessage::fwdDate),
		make_column("fwdPostAuthor", &DeletedMessage::fwdPostAuthor),
		make_column("replyFlags", &DeletedMessage::replyFlags),
		make_column("replyMessageId", &DeletedMessage::replyMessageId),
		make_column("replyPeerId", &DeletedMessage::replyPeerId),
		make_column("replyTopId", &DeletedMessage::replyTopId),
		make_column("replyForumTopic", &DeletedMessage::replyForumTopic),
		make_column("replySerialized", &DeletedMessage::replySerialized),
		make_column("entityCreateDate", &DeletedMessage::entityCreateDate),
		make_column("text", &DeletedMessage::text),
		make_column("textEntities", &DeletedMessage::textEntities),
		make_column("mediaPath", &DeletedMessage::mediaPath),
		make_column("hqThumbPath", &DeletedMessage::hqThumbPath),
		make_column("documentType", &DeletedMessage::documentType),
		make_column("mediaDc", &DeletedMessage::mediaDc, default_value(0)),
		make_column("mediaSize", &DeletedMessage::mediaSize, default_value(0)),
		make_column("documentSerialized", &DeletedMessage::documentSerialized),
		make_column("thumbsSerialized", &DeletedMessage::thumbsSerialized),
		make_column("documentAttributesSerialized", &DeletedMessage::documentAttributesSerialized),
		make_column("mimeType", &DeletedMessage::mimeType)
	),
	make_table<EditedMessage>(
		"EditedMessage",
		make_column("fakeId", &EditedMessage::fakeId, primary_key().autoincrement()),
		make_column("accountId", &EditedMessage::accountId, default_value(0)),
		make_column("userId", &EditedMessage::userId),
		make_column("dialogId", &EditedMessage::dialogId),
		make_column("groupedId", &EditedMessage::groupedId),
		make_column("peerId", &EditedMessage::peerId),
		make_column("fromId", &EditedMessage::fromId),
		make_column("topicId", &EditedMessage::topicId),
		make_column("messageId", &EditedMessage::messageId),
		make_column("date", &EditedMessage::date),
		make_column("flags", &EditedMessage::flags),
		make_column("editDate", &EditedMessage::editDate),
		make_column("views", &EditedMessage::views),
		make_column("fwdFlags", &EditedMessage::fwdFlags),
		make_column("fwdFromId", &EditedMessage::fwdFromId),
		make_column("fwdName", &EditedMessage::fwdName),
		make_column("fwdDate", &EditedMessage::fwdDate),
		make_column("fwdPostAuthor", &EditedMessage::fwdPostAuthor),
		make_column("replyFlags", &EditedMessage::replyFlags),
		make_column("replyMessageId", &EditedMessage::replyMessageId),
		make_column("replyPeerId", &EditedMessage::replyPeerId),
		make_column("replyTopId", &EditedMessage::replyTopId),
		make_column("replyForumTopic", &EditedMessage::replyForumTopic),
		make_column("replySerialized", &EditedMessage::replySerialized),
		make_column("entityCreateDate", &EditedMessage::entityCreateDate),
		make_column("text", &EditedMessage::text),
		make_column("textEntities", &EditedMessage::textEntities),
		make_column("mediaPath", &EditedMessage::mediaPath),
		make_column("hqThumbPath", &EditedMessage::hqThumbPath),
		make_column("documentType", &EditedMessage::documentType),
		make_column("mediaDc", &EditedMessage::mediaDc, default_value(0)),
		make_column("mediaSize", &EditedMessage::mediaSize, default_value(0)),
		make_column("documentSerialized", &EditedMessage::documentSerialized),
		make_column("thumbsSerialized", &EditedMessage::thumbsSerialized),
		make_column("documentAttributesSerialized", &EditedMessage::documentAttributesSerialized),
		make_column("mimeType", &EditedMessage::mimeType)
	),
	make_table<DeletedDialog>(
		"DeletedDialog",
		make_column("fakeId", &DeletedDialog::fakeId, primary_key().autoincrement()),
		make_column("userId", &DeletedDialog::userId),
		make_column("dialogId", &DeletedDialog::dialogId),
		make_column("peerId", &DeletedDialog::peerId),
		make_column("folderId", &DeletedDialog::folderId),
		make_column("topMessage", &DeletedDialog::topMessage),
		make_column("lastMessageDate", &DeletedDialog::lastMessageDate),
		make_column("flags", &DeletedDialog::flags),
		make_column("entityCreateDate", &DeletedDialog::entityCreateDate)
	),
	make_table<RegexFilter>(
		"RegexFilter",
		make_column("id", &RegexFilter::id, primary_key()),
		make_column("text", &RegexFilter::text),
		make_column("enabled", &RegexFilter::enabled),
		make_column("reversed", &RegexFilter::reversed),
		make_column("caseInsensitive", &RegexFilter::caseInsensitive),
		make_column("dialogId", &RegexFilter::dialogId)
	),
	make_table<RegexFilterGlobalExclusion>(
		"RegexFilterGlobalExclusion",
		make_column("fakeId", &RegexFilterGlobalExclusion::fakeId, primary_key().autoincrement()),
		make_column("dialogId", &RegexFilterGlobalExclusion::dialogId),
		make_column("filterId", &RegexFilterGlobalExclusion::filterId)
	),
	make_table<SpyMessageRead>(
		"SpyMessageRead",
		make_column("fakeId", &SpyMessageRead::fakeId, primary_key().autoincrement()),
		make_column("userId", &SpyMessageRead::userId),
		make_column("dialogId", &SpyMessageRead::dialogId),
		make_column("messageId", &SpyMessageRead::messageId),
		make_column("entityCreateDate", &SpyMessageRead::entityCreateDate)
	),
	make_table<SpyMessageContentsRead>(
		"SpyMessageContentsRead",
		make_column("fakeId", &SpyMessageContentsRead::fakeId, primary_key().autoincrement()),
		make_column("userId", &SpyMessageContentsRead::userId),
		make_column("dialogId", &SpyMessageContentsRead::dialogId),
		make_column("messageId", &SpyMessageContentsRead::messageId),
		make_column("entityCreateDate", &SpyMessageContentsRead::entityCreateDate)
	)
);
}

auto storage = MakeArchiveStorage(kDatabasePath);

namespace {

// Archive reads run from crl::async while message handling writes on the main
// thread. Serialize all storage access and keep one connection open after
// initialization so connection-local SQLite settings remain active for every
// access.
std::mutex DatabaseMutex;

constexpr auto kMaxArchivePageSize = 128;
constexpr auto kMaxArchiveSearchBytes = std::size_t(4 * 1024);
constexpr auto kSalvagePageSize = 256;

} // namespace

namespace AyuMigrations {

void migrateToV1(decltype(storage) &storage) {
	// drop RegexFilter table as we've added primary_key()
	try {
		storage.drop_table_if_exists("RegexFilter");
		LOG(("Migration to V1 successful."));
	} catch (const std::exception &ex) {
		LOG(("Migration to V1 failed: %1").arg(ex.what()));
	}
}

}

constexpr auto kLatestVersion = 1;

void runMigrations(decltype(storage) &storage) {
	const std::map<int, Fn<void(decltype(storage) &)>> migrations = {
		{1, AyuMigrations::migrateToV1},
	};

	int currentVersion = 0;
	try {
		if (auto versionRow = storage.get_pointer<SchemaVersion>(1)) {
			currentVersion = versionRow->version;
		} else {
			storage.insert(SchemaVersion{1, 0});
		}
	} catch (...) {
		LOG(("No SchemaVersion, assuming 0"));
		try {
			storage.insert(SchemaVersion{1, 0});
		} catch (const std::exception &ex) {
			LOG(("Failed to create SchemaVersion: %1").arg(ex.what()));
			return;
		} catch (...) {
			LOG(("Failed to create SchemaVersion"));
			return;
		}
	}

	if (currentVersion >= kLatestVersion) {
		LOG(("Database is ok"));
		return;
	}

	LOG(("Database version: %1. Latest version: %2.").arg(currentVersion).arg(kLatestVersion));

	for (int v = currentVersion + 1; v <= kLatestVersion; ++v) {
		if (migrations.contains(v)) {
			try {
				LOG(("Migration for version: %1").arg(v));
				storage.begin_transaction();

				migrations.at(v)(storage);

				storage.update_all(set(c(&SchemaVersion::version) = v), where(c(&SchemaVersion::id) == 1));
				storage.commit();
				LOG(("Applied migration for version: %1.").arg(v));
			} catch (...) {
				try {
					storage.rollback();
				} catch (...) {
					LOG(("Failed to roll back migration for version: %1.").arg(v));
				}
				LOG(("Failed to apply migration for version: %1.").arg(v));
				throw; // initialize() recreates the database.
			}
		}
	}
}

namespace AyuDatabase {

namespace {

// Returns the new path of the database, empty if it could not be moved. The
// main file goes last, without the other two it would lose recent changes.
QString moveCurrentDatabase() {
	const auto from = QString(kDatabasePath);
	const auto to = QString("./tdata/ayudata_%1.db").arg(base::unixtime::now());
	if (!QFile::exists(from)) {
		return QString();
	}
	auto moved = std::vector<const char*>();
	for (const auto suffix : { "-shm", "-wal", "" }) {
		if (!QFile::exists(from + suffix)) {
			continue;
		} else if (!QFile::rename(from + suffix, to + suffix)) {
			for (const auto done : moved) {
				QFile::rename(to + done, from + done);
			}
			return QString();
		}
		moved.push_back(suffix);
	}
	return to;
}

QString readDamagedMarker() {
	QFile marker(kDamagedMarkerPath);
	return marker.open(QIODevice::ReadOnly)
		? QString::fromUtf8(marker.readAll())
		: QString();
}

bool writeDamagedMarker(const QString &movedPath = QString()) {
	QFile marker(kDamagedMarkerPath);
	const auto bytes = movedPath.toUtf8();
	return marker.open(QIODevice::WriteOnly)
		&& marker.write(bytes) == bytes.size()
		&& marker.flush();
}

// Copies everything that can still be read. The pages before the damaged
// place are read forward and the pages after it are read backward.
template<typename Table>
int salvageRows(decltype(storage) &from) {
	const auto id = column<Table>(&Table::fakeId);
	auto copied = 0;
	auto first = ID(0);
	auto last = std::numeric_limits<ID>::max();
	const auto copy = [&](bool forward) {
		auto page = kSalvagePageSize;
		while (true) {
			auto rows = std::vector<Table>();
			try {
				const auto between = where(id > first and id < last);
				rows = forward
					? from.get_all<Table>(
						between,
						order_by(id).asc(),
						limit(page))
					: from.get_all<Table>(
						between,
						order_by(id).desc(),
						limit(page));
			} catch (const std::exception &) {
				if (page == 1) {
					return false;
				}
				page = 1;
				continue;
			}
			if (rows.empty()) {
				return true;
			}
			for (const auto &row : rows) {
				storage.replace(row);
				(forward ? first : last) = row.fakeId;
				++copied;
			}
		}
	};
	if (!copy(true)) {
		copy(false);
	}
	return copied;
}

// The ids are read from the index and the filters one by one, so that
// a damaged page loses only the filters it holds.
int salvageFilters(decltype(storage) &from) {
	auto copied = 0;
	const auto ids = from.select(
		&RegexFilter::id,
		order_by(&RegexFilter::id));
	for (const auto &id : ids) {
		try {
			storage.replace(from.get<RegexFilter>(id));
			++copied;
		} catch (const std::exception &ex) {
			LOG(("Archive repair: lost a filter: %1").arg(ex.what()));
		}
	}
	return copied;
}

void salvageDatabase(const QString &path) {
	auto from = MakeArchiveStorage(path.toStdString());
	const auto guarded = [](const char *name, auto &&method) {
		try {
			storage.begin_transaction();
			const auto copied = method();
			storage.commit();
			LOG(("Archive repair: %1 rows of %2 restored."
				).arg(copied
				).arg(name));
		} catch (const std::exception &ex) {
			try {
				storage.rollback();
			} catch (...) {
			}
			LOG(("Archive repair: failed to restore %1: %2"
				).arg(name
				).arg(ex.what()));
		}
	};
	guarded("RegexFilter", [&] {
		return salvageFilters(from);
	});
	guarded("RegexFilterGlobalExclusion", [&] {
		return salvageRows<RegexFilterGlobalExclusion>(from);
	});
	guarded("DeletedMessage", [&] {
		return salvageRows<DeletedMessage>(from);
	});
	guarded("EditedMessage", [&] {
		return salvageRows<EditedMessage>(from);
	});
	guarded("DeletedDialog", [&] {
		return salvageRows<DeletedDialog>(from);
	});
	guarded("SpyMessageRead", [&] {
		return salvageRows<SpyMessageRead>(from);
	});
	guarded("SpyMessageContentsRead", [&] {
		return salvageRows<SpyMessageContentsRead>(from);
	});
}

// Runs on a background thread with its own connection, so neither the launch
// nor the archive writes wait for it.
bool isDatabaseDamaged() {
	auto handle = (sqlite3*)nullptr;
	const auto closeGuard = gsl::finally([&] {
		sqlite3_close(handle);
	});
	const auto isDamagedCode = [](int code) {
		return ((code & 0xFF) == SQLITE_CORRUPT)
			|| ((code & 0xFF) == SQLITE_NOTADB);
	};
	if (const auto code = sqlite3_open_v2(
			kDatabasePath,
			&handle,
			SQLITE_OPEN_READONLY,
			nullptr); code != SQLITE_OK) {
		return isDamagedCode(code);
	}
	sqlite3_busy_timeout(handle, 5000);

	auto statement = (sqlite3_stmt*)nullptr;
	const auto finalizeGuard = gsl::finally([&] {
		sqlite3_finalize(statement);
	});
	if (const auto code = sqlite3_prepare_v2(
			handle,
			"PRAGMA quick_check(1)",
			-1,
			&statement,
			nullptr); code != SQLITE_OK) {
		return isDamagedCode(code);
	}
	const auto code = sqlite3_step(statement);
	if (code != SQLITE_ROW) {
		return isDamagedCode(code);
	}
	const auto text = sqlite3_column_text(statement, 0);
	return text && (qstrcmp(reinterpret_cast<const char*>(text), "ok") != 0);
}

} // namespace

void checkForDamage(Fn<void()> damaged) {
	crl::async([damaged = std::move(damaged)]() mutable {
		if (!isDatabaseDamaged()) {
			return;
		}
		LOG(("Archive database is damaged, it will be repaired on restart."));
		if (!writeDamagedMarker()) {
			LOG(("Archive repair: could not write the marker."));
			return;
		}
		crl::on_main(std::move(damaged));
	});
}

void initialize() {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	const auto recover = [&] {
		try {
			// Not empty if the previous repair was interrupted. Copying the
			// same rows again is safe, they keep their ids.
			auto moved = readDamagedMarker();
			if (moved.isEmpty() || !QFile::exists(moved)) {
				const auto had = QFile::exists(kDatabasePath);
				moved = moveCurrentDatabase();
				if (had && moved.isEmpty()) {
					LOG(("Archive repair: could not move the file."));
					return;
				}
				writeDamagedMarker(moved);
			}
			storage.sync_schema(true);
			// The schema is already the latest one. With an older version here
			// the next launch would migrate it and drop the saved filters.
			storage.replace(SchemaVersion{1, kLatestVersion});
			if (!moved.isEmpty()) {
				salvageDatabase(moved);
			}
			QFile::remove(kDamagedMarkerPath);
		} catch (const std::exception &recoveryError) {
			LOG(("Database recovery failed: %1").arg(recoveryError.what()));
		} catch (...) {
		}
	};
	if (QFile::exists(kDamagedMarkerPath)) {
		recover();
	}
	try {
		storage.sync_schema(true);

		runMigrations(storage);

		storage.sync_schema(true);
	} catch (const std::exception &ex) {
		LOG(("Database initialization failed: %1").arg(ex.what()));
		recover();
	} catch (...) {
		LOG(("Database initialization failed"));
		recover();
	}
	try {
		// WAL + synchronous=NORMAL trades a small, well-understood risk
		// (losing the last commit, never DB corruption, on an actual power
		// loss/OS crash) for avoiding a full fsync on every single
		// transaction commit. Keep the connection open after initialization:
		// sqlite_orm documents this as the safe mode for shared, multithreaded
		// file-backed storage and it avoids reopening the archive per operation.
		storage.open_forever();
		storage.pragma.journal_mode(sqlite_orm::journal_mode::WAL);
		storage.pragma.synchronous(1); // NORMAL
	} catch (const std::exception &ex) {
		LOG(("Failed to configure archive database connection: %1").arg(ex.what()));
	}
}

void addEditedMessage(const EditedMessage &message) {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		storage.begin_transaction();
		storage.insert(message);
		storage.commit();
	} catch (std::exception &ex) {
		try {
			storage.rollback();
		} catch (...) {
		}
		LOG(("Failed to save edited message for some reason: %1").arg(ex.what()));
	}
}

std::vector<EditedMessage> getEditedMessages(ID accountId, ID userId, ID dialogId, ID messageId, ID minId, ID maxId, int totalLimit) {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		const auto pageSize = std::clamp(totalLimit, 0, kMaxArchivePageSize);
		return storage.get_all<EditedMessage>(
			where(
				ArchiveOwnedBy<EditedMessage>(accountId, userId, PeerId::kChatTypeMask) and
				column<EditedMessage>(&EditedMessage::dialogId) == dialogId and
				column<EditedMessage>(&EditedMessage::messageId) == messageId and
				(column<EditedMessage>(&EditedMessage::fakeId) > minId or minId == 0) and
				(column<EditedMessage>(&EditedMessage::fakeId) < maxId or maxId == 0)
			),
			order_by(column<EditedMessage>(&EditedMessage::fakeId)).desc(),
			limit(pageSize)
		);
	} catch (const std::exception &ex) {
		LOG(("Failed to load edited message revisions: %1").arg(ex.what()));
		return {};
	}
}

bool hasRevisions(ID accountId, ID userId, ID dialogId, ID messageId) {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		return !storage.select(
			columns(column<EditedMessage>(&EditedMessage::messageId)),
			where(
				ArchiveOwnedBy<EditedMessage>(accountId, userId, PeerId::kChatTypeMask) and
				column<EditedMessage>(&EditedMessage::dialogId) == dialogId and
				column<EditedMessage>(&EditedMessage::messageId) == messageId
			),
			limit(1)
		).empty();
	} catch (std::exception &ex) {
		LOG(("Failed to check if message has revisions: %1").arg(ex.what()));
		return false;
	}
}

void removeEditedMessage(ID fakeId) {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		storage.remove_all<EditedMessage>(
			where(column<EditedMessage>(&EditedMessage::fakeId) == fakeId)
		);
	} catch (std::exception &ex) {
		LOG(("Failed to remove edited message: %1").arg(ex.what()));
	}
}

void addDeletedMessage(const DeletedMessage &message) {
	addDeletedMessages(std::span(&message, 1));
}

void addDeletedMessages(std::span<const DeletedMessage> messages) {
	if (messages.empty()) {
		return;
	}
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		storage.begin_transaction();
		for (const auto &message : messages) {
			const auto duplicate = storage.select(
				columns(column<DeletedMessage>(&DeletedMessage::messageId)),
				where(
					ArchiveOwnedBy<DeletedMessage>(
						message.accountId,
						message.userId,
						PeerId::kChatTypeMask) and
					column<DeletedMessage>(&DeletedMessage::dialogId) == message.dialogId and
					column<DeletedMessage>(&DeletedMessage::messageId) == message.messageId
				),
				limit(1)
			);
			if (!duplicate.empty()) {
				continue;
			}
			storage.insert(message);
		}
		storage.commit();
	} catch (std::exception &ex) {
		try {
			storage.rollback();
		} catch (...) {
		}
		LOG(("Failed to save deleted messages batch for some reason: %1").arg(ex.what()));
	}
}

std::vector<DeletedMessage> getDeletedMessages(ID accountId, ID userId, ID dialogId, ID topicId, ID minId, ID maxId, int totalLimit, const std::string &searchQuery) {
	if (searchQuery.size() > kMaxArchiveSearchBytes) {
		return {};
	}
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		const auto pageSize = std::clamp(totalLimit, 0, kMaxArchivePageSize);
		if (searchQuery.empty()) {
			return storage.get_all<DeletedMessage>(
				where(
					ArchiveOwnedBy<DeletedMessage>(accountId, userId, PeerId::kChatTypeMask) and
					column<DeletedMessage>(&DeletedMessage::dialogId) == dialogId and
					(column<DeletedMessage>(&DeletedMessage::topicId) == topicId or topicId == 0) and
					(column<DeletedMessage>(&DeletedMessage::messageId) > minId or minId == 0) and
					(column<DeletedMessage>(&DeletedMessage::messageId) < maxId or maxId == 0)
				),
				order_by(column<DeletedMessage>(&DeletedMessage::messageId)).desc(),
				limit(pageSize)
			);
		}

		std::string escaped;
		escaped.reserve(searchQuery.size());
		for (const auto c : searchQuery) {
			if (c == '%' || c == '_' || c == '\\') {
				escaped += '\\';
			}
			escaped += c;
		}
		const auto pattern = "%" + escaped + "%";
		return storage.get_all<DeletedMessage>(
			where(
				ArchiveOwnedBy<DeletedMessage>(accountId, userId, PeerId::kChatTypeMask) and
				column<DeletedMessage>(&DeletedMessage::dialogId) == dialogId and
				(column<DeletedMessage>(&DeletedMessage::topicId) == topicId or topicId == 0) and
				(column<DeletedMessage>(&DeletedMessage::messageId) > minId or minId == 0) and
				(column<DeletedMessage>(&DeletedMessage::messageId) < maxId or maxId == 0) and
				like(column<DeletedMessage>(&DeletedMessage::text), pattern, "\\")
			),
			order_by(column<DeletedMessage>(&DeletedMessage::messageId)).desc(),
			limit(pageSize)
		);
	} catch (const std::exception &ex) {
		LOG(("Failed to load deleted messages: %1").arg(ex.what()));
		return {};
	}
}

bool hasDeletedMessages(ID accountId, ID userId, ID dialogId, ID topicId) {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		return !storage.select(
			columns(column<DeletedMessage>(&DeletedMessage::dialogId)),
			where(
				ArchiveOwnedBy<DeletedMessage>(accountId, userId, PeerId::kChatTypeMask) and
				column<DeletedMessage>(&DeletedMessage::dialogId) == dialogId and
				(column<DeletedMessage>(&DeletedMessage::topicId) == topicId or topicId == 0)
			),
			limit(1)
		).empty();
	} catch (std::exception &ex) {
		LOG(("Failed to check if dialog has deleted message: %1").arg(ex.what()));
		return false;
	}
}

void removeDeletedMessage(ID accountId, ID userId, ID dialogId, ID messageId) {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		storage.remove_all<DeletedMessage>(
			where(
				ArchiveOwnedBy<DeletedMessage>(accountId, userId, PeerId::kChatTypeMask) and
				column<DeletedMessage>(&DeletedMessage::dialogId) == dialogId and
				column<DeletedMessage>(&DeletedMessage::messageId) == messageId
			)
		);
	} catch (std::exception &ex) {
		LOG(("Failed to remove deleted message: %1").arg(ex.what()));
	}
}

void clearDeletedMessages(ID accountId, ID userId, ID dialogId, ID topicId) {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		storage.remove_all<DeletedMessage>(
			where(
				ArchiveOwnedBy<DeletedMessage>(accountId, userId, PeerId::kChatTypeMask) and
				column<DeletedMessage>(&DeletedMessage::dialogId) == dialogId and
				(column<DeletedMessage>(&DeletedMessage::topicId) == topicId or topicId == 0)
			)
		);
	} catch (const std::exception &ex) {
		LOG(("Failed to clear deleted messages: %1").arg(ex.what()));
	}
}

template<typename T>
std::vector<T> getAllT() {
	try {
		return storage.get_all<T>();
	} catch (std::exception &ex) {
		LOG(("Failed to get all: %1").arg(ex.what()));
		return {};
	}
}

std::vector<RegexFilter> getAllRegexFilters() {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	return getAllT<RegexFilter>();
}

std::vector<RegexFilterGlobalExclusion> getAllFiltersExclusions() {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	return getAllT<RegexFilterGlobalExclusion>();
}

std::vector<RegexFilter> getExcludedByDialogId(ID dialogId) {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		return storage.get_all<RegexFilter>(
			where(in(&RegexFilter::id,
					 storage.select(columns(&RegexFilterGlobalExclusion::filterId),
									where(is_equal(&RegexFilterGlobalExclusion::dialogId, dialogId))
					 )
			))
		);
	} catch (std::exception &ex) {
		LOG(("Failed to get excluded by dialog id: %1").arg(ex.what()));
		return {};
	}
}

int getCount() {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		return storage.count<RegexFilter>();
	} catch (std::exception &ex) {
		LOG(("Failed to get count: %1").arg(ex.what()));
		return 0;
	}
}

RegexFilter getById(std::vector<char> id) {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		return storage.get<RegexFilter>(
			where(column<RegexFilter>(&RegexFilter::id) == std::move(id))
		);
	} catch (std::exception &ex) {
		LOG(("Failed to get filters by id: %1").arg(ex.what()));
		return {};
	}
}

std::vector<RegexFilter> getShared() {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		return storage.get_all<RegexFilter>(
			where(is_null(column<RegexFilter>(&RegexFilter::dialogId)))
		);
	} catch (std::exception &ex) {
		LOG(("Failed to get shared filters: %1").arg(ex.what()));
		return {};
	}
}

std::vector<RegexFilter> getByDialogId(ID dialogId) {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		return storage.get_all<RegexFilter>(
			where(column<RegexFilter>(&RegexFilter::dialogId) == dialogId)
		);
	} catch (std::exception &ex) {
		LOG(("Failed to get filters by dialog id: %1").arg(ex.what()));
		return {};
	}
}

void addRegexFilter(const RegexFilter &filter) {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		storage.begin_transaction();
		storage.replace(filter); // we're using replace as we set std::vector<char> as primary key
		storage.commit();
	} catch (std::exception &ex) {
		try {
			storage.rollback();
		} catch (...) {
		}
		LOG(("Failed to save regex filter for some reason: %1").arg(ex.what()));
	}
}

void addRegexExclusion(const RegexFilterGlobalExclusion &exclusion) {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		storage.begin_transaction();
		storage.insert(exclusion);
		storage.commit();
	} catch (std::exception &ex) {
		try {
			storage.rollback();
		} catch (...) {
		}
		LOG(("Failed to save regex filter exclusion for some reason: %1").arg(ex.what()));
	}
}

void updateRegexFilter(const RegexFilter &filter) {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		storage.update_all(
			set(
				c(&RegexFilter::text) = filter.text,
				c(&RegexFilter::enabled) = filter.enabled,
				c(&RegexFilter::reversed) = filter.reversed,
				c(&RegexFilter::caseInsensitive) = filter.caseInsensitive,
				c(&RegexFilter::dialogId) = filter.dialogId
			),
			where(c(&RegexFilter::id) == filter.id)
		);
	} catch (std::exception &ex) {
		LOG(("Failed to update regex filter for some reason: %1").arg(ex.what()));
	}
}

void deleteFilter(const std::vector<char> &id) {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		storage.remove_all<RegexFilter>(
			where(column<RegexFilter>(&RegexFilter::id) == id)
		);
	} catch (std::exception &ex) {
		LOG(("Failed to delete regex filter for some reason: %1").arg(ex.what()));
	}
}

void deleteExclusionsByFilterId(const std::vector<char> &id) {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		storage.remove_all<RegexFilterGlobalExclusion>(
			where(column<RegexFilterGlobalExclusion>(&RegexFilterGlobalExclusion::filterId) == id)
		);
	} catch (std::exception &ex) {
		LOG(("Failed to delete regex filter exclusion by filter id for some reason: %1").arg(ex.what()));
	}
}

void deleteExclusion(ID dialogId, std::vector<char> filterId) {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		storage.remove_all<RegexFilterGlobalExclusion>(
			where(column<RegexFilterGlobalExclusion>(&RegexFilterGlobalExclusion::filterId) == filterId and
				column<RegexFilterGlobalExclusion>(&RegexFilterGlobalExclusion::dialogId) == dialogId
			)
		);
	} catch (std::exception &ex) {
		LOG(("Failed to delete regex filter exclusion for some reason: %1").arg(ex.what()));
	}
}

void deleteAllFilters() {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		storage.remove_all<RegexFilter>();
	} catch (std::exception &ex) {
		LOG(("Failed to delete all regex filter for some reason: %1").arg(ex.what()));
	}
}

void deleteAllExclusions() {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		storage.remove_all<RegexFilterGlobalExclusion>();
	} catch (std::exception &ex) {
		LOG(("Failed to delete all regex filter exclusions for some reason: %1").arg(ex.what()));
	}
}

bool hasFilters() {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		return !storage.select(
			columns(column<RegexFilter>(&RegexFilter::id)),
			limit(1)
		).empty();
	} catch (std::exception &ex) {
		LOG(("Failed to check if there's any filters: %1").arg(ex.what()));
		return false;
	}
}

bool hasPerDialogFilters() {
	const std::lock_guard<std::mutex> lock(DatabaseMutex);
	try {
		return
			!storage.select(
				columns(column<RegexFilter>(&RegexFilter::id)),
				where(is_not_null(column<RegexFilter>(&RegexFilter::dialogId))),
				limit(1)
			).empty() ||
			!storage.select(
				columns(column<RegexFilterGlobalExclusion>(&RegexFilterGlobalExclusion::fakeId)),
				limit(1)
			).empty();
	} catch (std::exception &ex) {
		LOG(("Failed to check if there's any filters: %1").arg(ex.what()));
		return false;
	}
}

}
