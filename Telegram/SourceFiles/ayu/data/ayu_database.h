// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#pragma once

#include "ayu/data/entities.h"

#include <functional>
#include <span>

class SchemaVersion
{
public:
	int id;
	int version;
};

namespace AyuDatabase {

void initialize();

// Checks the file on a background thread. If it is damaged the next launch
// repairs it, and the callback is called on the main thread.
void checkForDamage(Fn<void()> damaged);

void addEditedMessage(const EditedMessage &message);
std::vector<EditedMessage> getEditedMessages(ID accountId, ID userId, ID dialogId, ID messageId, ID minId, ID maxId, int totalLimit);
bool hasRevisions(ID accountId, ID userId, ID dialogId, ID messageId);
void removeEditedMessage(ID fakeId);

void addDeletedMessage(const DeletedMessage &message);
void addDeletedMessages(std::span<const DeletedMessage> messages);
std::vector<DeletedMessage> getDeletedMessages(ID accountId, ID userId, ID dialogId, ID topicId, ID minId, ID maxId, int totalLimit, const std::string &searchQuery = "");
bool hasDeletedMessages(ID accountId, ID userId, ID dialogId, ID topicId);
void removeDeletedMessage(ID accountId, ID userId, ID dialogId, ID messageId);
void clearDeletedMessages(ID accountId, ID userId, ID dialogId, ID topicId);

std::vector<RegexFilter> getAllRegexFilters();
RegexFilter getById(std::vector<char> id);
std::vector<RegexFilter> getShared();
std::vector<RegexFilter> getByDialogId(ID dialogId);
std::vector<RegexFilterGlobalExclusion> getAllFiltersExclusions();
std::vector<RegexFilter> getExcludedByDialogId(ID dialogId);

int getCount();


void addRegexFilter(const RegexFilter &filter);
void addRegexExclusion(const RegexFilterGlobalExclusion &exclusion);

void updateRegexFilter(const RegexFilter &filter);

void deleteFilter(const std::vector<char> &id);
void deleteExclusionsByFilterId(const std::vector<char> &id);
void deleteExclusion(ID dialogId, std::vector<char> filterId);

void deleteAllFilters();
void deleteAllExclusions();

bool hasFilters();
bool hasPerDialogFilters();

}
