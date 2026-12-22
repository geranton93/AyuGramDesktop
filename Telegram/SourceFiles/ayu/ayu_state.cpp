// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "ayu/ayu_state.h"

#include "ayu/ayu_settings.h"
#include "main/main_session.h"

namespace AyuState {

// Message ids of private chats are counted separately in every account.
using HiddenKey = std::pair<uint64, PeerId>;
base::flat_map<HiddenKey, base::flat_set<MsgId>> hiddenMessages;
Main::Session *disableGhostModeOnStoryCloseSession = nullptr;

[[nodiscard]] HiddenKey KeyFor(not_null<HistoryItem*> item) {
	const auto history = item->history();
	return { history->session().uniqueId(), history->peer->id };
}

void hide(not_null<HistoryItem*> item) {
	hiddenMessages[KeyFor(item)].emplace(item->id);
}

bool isHidden(not_null<HistoryItem*> item) {
	const auto it = hiddenMessages.find(KeyFor(item));
	return (it != hiddenMessages.end()) && it->second.contains(item->id);
}

void setDisableGhostModeOnStoryClose(Main::Session *session) {
	disableGhostModeOnStoryCloseSession = session;
}

void disableGhostModeOnStoryClose(Main::Session *session) {
	if (disableGhostModeOnStoryCloseSession != session) {
		return;
	}
	disableGhostModeOnStoryCloseSession = nullptr;
	if (session) {
		AyuSettings::ghost(session).setGhostModeEnabled(false);
	}
}

}
