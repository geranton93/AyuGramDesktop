// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "ayu/ui/context_menu/context_menu.h"

#include "apiwrap.h"
#include "lang_auto.h"
#include "mainwidget.h"
#include "api/api_sending.h"
#include "ayu/ayu_settings.h"
#include "ayu/ayu_state.h"
#include "ayu/ayu_worker.h"
#include "ayu/data/messages_storage.h"
#include "ayu/features/filters/filter_regex.h"
#include "ayu/features/filters/filters_controller.h"
#include "ayu/features/forward/ayu_forward.h"
#include "ayu/features/forward/ayu_forward_rich.h"
#include "ayu/ui/boxes/delete_my_messages_box.h"
#include "ayu/ui/boxes/remove_media_box.h"
#include "ayu/ui/context_menu/menu_item_subtext.h"
#include "ayu/ui/message_history/history_section.h"
#include "ayu/ui/settings/filters/edit_filter.h"
#include "ayu/ui/settings/filters/settings_filters_list.h"
#include "ayu/utils/qt_key_modifiers_extended.h"
#include "ayu/utils/telegram_helpers.h"
#include "base/call_delayed.h"
#include "base/random.h"
#include "base/unixtime.h"
#include "base/weak_ptr.h"
#include "core/file_utilities.h"
#include "data/data_channel.h"
#include "data/data_chat.h"
#include "data/data_forum_topic.h"
#include "data/data_search_controller.h"
#include "data/data_session.h"
#include "data/data_user.h"
#include "dialogs/dialogs_key.h"
#include "history/history.h"
#include "history/history_item_components.h"
#include "history/view/history_view_context_menu.h"
#include "history/view/history_view_element.h"
#include "main/main_session.h"
#include "main/session/send_as_peers.h"
#include "styles/style_ayu_icons.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"
#include "ui/boxes/confirm_box.h"
#include "ui/widgets/popup_menu.h"
#include "ui/widgets/menu/menu_add_action_callback_factory.h"
#include "window/window_peer_menu.h"
#include "window/window_session_controller.h"

namespace AyuUi {

namespace {

Fn<void()> ClearDeletedMessagesHandler(not_null<Window::SessionController*> controller, not_null<PeerData*> peer, ID topicId) {
	return [=] {
		controller->show(Ui::MakeConfirmBox({
			.text = tr::ayu_ClearDeletedMessagesText(tr::now),
			.confirmed = [=](Fn<void()> &&close) {
				AyuMessages::clearDeletedMessages(peer, topicId);
				peer->owner().history(peer)->destroyDeletedMessages(
					MsgId(topicId));
				close();
			},
			.confirmText = tr::ayu_ClearDeletedMessagesActionText(tr::now),
			.cancelText = tr::lng_cancel(),
			.confirmStyle = &st::attentionBoxButton,
		}));
	};
}


Fn<void()> DeleteMyMessagesHandler(
		not_null<Window::SessionController*> controller,
		not_null<PeerData*> peer) {
	return [=] {
		if (!controller->showFrozenError()) {
			controller->show(Box(FillDeleteMyMessagesBox, peer, controller));
		}
	};
}

[[nodiscard]] bool CanToggleGhostTrustedChatException(PeerData *peerData) {
	const auto user = peerData ? peerData->asUser() : nullptr;
	return user && !user->isSelf() && !user->isBot();
}

}

bool needToShowItem(ContextMenuVisibility state) {
	return state == ContextMenuVisibility::Visible
		|| (state == ContextMenuVisibility::VisibleWithModifier && base::IsExtendedContextMenuModifierPressed());
}

void AddAyuGramActions(PeerData *peerData,
							   Data::Thread *thread,
							   not_null<Window::SessionController*> sessionController,
							   const Window::PeerMenuCallback &addCallback) {
	if (!peerData) {
		return;
	}

	const auto &settings = AyuSettings::getInstance();
	const auto user = peerData->asUser();
	const auto showFilters = settings.filtersEnabled()
		&& (!user || user->isBot());
	const auto saveDeletedMessages = settings.saveDeletedMessages();
	const auto showTrustedChatException = CanToggleGhostTrustedChatException(
		peerData);
	if (!showFilters && !saveDeletedMessages && !showTrustedChatException) {
		return;
	}

	const auto topic = peerData->isForum() && thread ? thread->asTopic() : nullptr;
	const auto topicId = topic ? topic->rootId().bare : 0;

	addCallback(Window::PeerMenuCallback::Args{
		.text = u"AyuGram"_q,
		.handler = nullptr,
		.icon = &st::menuIconGroupReactions,
		.fillSubmenu = [=](not_null<Ui::PopupMenu*> menu) {
			const auto addAction = Ui::Menu::CreateAddActionCallback(menu);
			if (showTrustedChatException) {
				AddGhostTrustedChatExceptionAction(peerData, addAction);
				if (showFilters || saveDeletedMessages) {
					addAction({ .isSeparator = true });
				}
			}
			if (showFilters) {
				addAction(
					tr::ayu_ViewFiltersMenuText(tr::now),
					[=]
					{
						sessionController->dialogId = getDialogIdFromPeer(peerData);
						sessionController->showExclude = true;
						sessionController->shadowBan = false;
						sessionController->showSettings(Settings::AyuFiltersList::Id());
					},
					&st::menuIconAddToFolder);
			}
			const auto filteredToggleShown = FiltersController::filteredMessagesShown(peerData);
			if (filteredToggleShown) {
				addAction(
					*filteredToggleShown
						? tr::ayu_HideFilteredMessagesMenuText(tr::now)
						: tr::ayu_ShowFilteredMessagesMenuText(tr::now),
					[=]
					{
						FiltersController::toggleFilteredMessagesShown(peerData);
					},
					*filteredToggleShown
						? &st::menuIconCaptionHide
						: &st::menuIconCaptionShow);
			}
			if (saveDeletedMessages) {
				addAction(
					tr::ayu_ViewDeletedMenuText(tr::now),
					[=]
					{
						if (const auto window = sessionController->session().tryResolveWindow()) {
							window->showSection(std::make_shared<MessageHistory::SectionMemento>(
								peerData,
								FullMsgId(),
								topicId));
						}
					},
					&st::menuIconArchive);
				if (showFilters || filteredToggleShown.value_or(false)) addAction({ .isSeparator = true });
				addAction({
					.text = tr::ayu_ClearDeletedMenuText(tr::now),
					.handler = ClearDeletedMessagesHandler(sessionController, peerData, topicId),
					.icon = &st::menuIconClearAttention,
					.isAttention = true,
				});
			}
		},
	});
}

void AddJumpToBeginningAction(PeerData *peerData,
							  Data::Thread *thread,
							  not_null<Window::SessionController*> sessionController,
							  const Window::PeerMenuCallback &addCallback) {
	const auto user = peerData->asUser();
	const auto group = peerData->isChat() ? peerData->asChat() : nullptr;
	const auto chat = peerData->isMegagroup()
						  ? peerData->asMegagroup()
						  : peerData->isChannel()
								? peerData->asChannel()
								: nullptr;
	const auto topic = peerData->isForum() ? thread->asTopic() : nullptr;
	if (!user && !group && !chat && !topic) {
		return;
	}
	if (topic && topic->creating()) {
		return;
	}

	const auto controller = sessionController;
	const auto requestFirstMessage = [=](
			not_null<PeerData*> peer,
			MsgId rootId,
			Fn<void(MsgId)> done)
	{
		const auto handle = [=](const MTPmessages_Messages &result) {
			auto first = MsgId();
			result.match([](const MTPDmessages_messagesNotModified &) {
			}, [&](const auto &data) {
				for (const auto &message : data.vmessages().v) {
					const auto id = IdFromMessage(message);
					if (message.type() != mtpc_messageEmpty
						&& (!first || id < first)) {
						first = id;
					}
				}
			});
			done(first);
		};
		const auto fail = [=](const MTP::Error &) {
			done(MsgId());
		};
		auto &api = controller->session().api();
		if (rootId) {
			api.request(MTPmessages_GetReplies(
				peer->input(),
				MTP_int(rootId),
				MTP_int(1), // offset_id
				MTP_int(0), // offset_date
				MTP_int(-100), // add_offset
				MTP_int(100),
				MTP_int(0), // max_id
				MTP_int(0), // min_id
				MTP_long(0) // hash
			)).done(crl::guard(controller, handle)
			).fail(crl::guard(controller, fail)).send();
		} else {
			api.request(MTPmessages_GetHistory(
				peer->input(),
				MTP_int(1), // offset_id
				MTP_int(0), // offset_date
				MTP_int(-100), // add_offset
				MTP_int(100),
				MTP_int(0), // max_id
				MTP_int(0), // min_id
				MTP_long(0) // hash
			)).done(crl::guard(controller, handle)
			).fail(crl::guard(controller, fail)).send();
		}
	};

	const auto jumpToDate = [=](Dialogs::Key key, auto callback)
	{
		const auto rootId = key.topic() ? key.topic()->rootId() : MsgId();
		const auto weak = base::make_weak(controller);
		controller->session().api().resolveJumpToDate(
			key,
			QDate(2013, 8, 1),
			[=](not_null<PeerData*> peer, MsgId id)
			{
				if (!weak.get()) {
					return;
				} else if (id) {
					callback(peer, id);
					return;
				}
				requestFirstMessage(peer, rootId, [=](MsgId first) {
					callback(peer, first);
				});
			});
	};

	const auto showPeerHistory = [=](auto peer, MsgId id)
	{
		controller->showPeerHistory(
			peer,
			Window::SectionShow::Way::Forward,
			id);
	};

	const auto showTopic = [=](not_null<Data::ForumTopic*> topic, MsgId id)
	{
		controller->showTopic(
			topic,
			id,
			Window::SectionShow::Way::Forward);
	};

	const auto weakTopic = base::make_weak(topic);
	const auto hadTopic = (topic != nullptr);
	const auto weakController = base::make_weak(controller);
	addCallback(
		tr::ayu_JumpToBeginning(tr::now),
		[=]
		{
			if (!weakController) {
				return;
			}
			const auto topic = weakTopic.get();
			if (hadTopic && !topic) {
				return;
			}
			if (user) {
				jumpToDate(controller->session().data().history(user), showPeerHistory);
			} else if (group && !chat) {
				jumpToDate(controller->session().data().history(group), showPeerHistory);
			} else if (chat && !topic) {
				if (!chat->migrateFrom() && chat->availableMinId() == 1) {
					showPeerHistory(chat, 1);
				} else {
					jumpToDate(controller->session().data().history(chat), showPeerHistory);
				}
			} else if (topic) {
				if (topic->isGeneral()) {
					showTopic(topic, 1);
				} else {
					jumpToDate(
						topic,
						[=](not_null<PeerData*>, MsgId id) {
							if (const auto topic = weakTopic.get()) {
								showTopic(topic, id);
							}
						});
				}
			}
		},
		&st::ayuToBeginningMenuIcon);
}

void AddOpenChannelAction(PeerData *peerData,
						  not_null<Window::SessionController*> sessionController,
						  const Window::PeerMenuCallback &addCallback) {
	if (!peerData || !peerData->isMegagroup()) {
		return;
	}

	const auto chat = peerData->asMegagroup()->discussionLink();
	if (!chat) {
		return;
	}

	addCallback(
		tr::lng_context_open_channel(tr::now),
		[=]
		{
			sessionController->showPeerHistory(chat, Window::SectionShow::Way::Forward);
		},
		&st::menuIconChannel);
}

void AddShadowBanAction(PeerData *peerData,
						const Window::PeerMenuCallback &addCallback) {
	const auto &settings = AyuSettings::getInstance();
	if (!peerData || !(peerData->isUser() || peerData->isBroadcast()) || !settings.filtersEnabled()) {
		return;
	}

	if (const auto user = peerData->asUser()) {
		if (user->isSelf()) {
			return;
		}
	}

	const auto realId = getDialogIdFromPeer(peerData);
	const auto shadowBanned = AyuSettings::getInstance().isShadowBanned(realId);
	const auto toggleShadowBan = [=]
	{
		if (shadowBanned) {
			AyuSettings::getInstance().removeShadowBan(realId);
		} else {
			AyuSettings::getInstance().addShadowBan(realId);
		}
	};

	addCallback({
		.text = (shadowBanned
					 ? tr::ayu_FiltersQuickUnshadowBan(tr::now)
					 : tr::ayu_FiltersQuickShadowBan(tr::now)),
		.handler = toggleShadowBan,
		.icon = shadowBanned ? &st::menuIconShowInChat : &st::menuIconStealth,
	});
}

void AddGhostTrustedChatExceptionAction(
		PeerData *peerData,
		const Window::PeerMenuCallback &addCallback) {
	if (!CanToggleGhostTrustedChatException(peerData)) {
		return;
	}

	const auto &ghost = AyuSettings::ghost(&peerData->session());
	const auto trusted = ghost.isTrustedChatException(peerData);
	addCallback({
		.text = trusted
			? tr::ayu_GhostUseDefaultsForTrustedChat(tr::now)
			: tr::ayu_GhostAlwaysSendReadsAndActivity(tr::now),
		.handler = [=] {
			auto &current = AyuSettings::ghost(&peerData->session());
			current.setTrustedChatException(
				peerData,
				!current.isTrustedChatException(peerData));
		},
		.icon = trusted ? &st::menuIconStealth : &st::menuIconMarkRead,
	});
}

void AddDeleteOwnMessagesAction(PeerData *peerData,
								Data::ForumTopic *topic,
								not_null<Window::SessionController*> sessionController,
								const Window::PeerMenuCallback &addCallback) {
	if (!peerData || topic) {
		return;
	}
	if (const auto chat = peerData->asChat()) {
		if (!chat->amIn()) {
			return;
		}
	} else if (const auto channel = peerData->asChannel()) {
		if (!channel->amIn()) {
			return;
		}
	} else {
		return;
	}
	addCallback({
		.text = tr::ayu_DeleteOwnMessages(tr::now),
		.handler = DeleteMyMessagesHandler(sessionController, peerData),
		.icon = &st::menuIconClearAttention,
		.isAttention = true,
	});
}

void AddRemoveMediaAction(
		PeerData *peerData,
		Data::ForumTopic *topic,
		not_null<Window::SessionController*> sessionController,
		const Window::PeerMenuCallback &addCallback) {
	if (!peerData
		|| (!peerData->isUser()
			&& !peerData->isChat()
			&& !peerData->isChannel())) {
		return;
	}
	if (const auto chat = peerData->asChat()) {
		if (!chat->amIn()) {
			return;
		}
	} else if (const auto channel = peerData->asChannel()) {
		const auto isGroup = peerData->isMegagroup();
		if (!channel->amIn()
			|| (!channel->canDeleteMessages()
				&& (!isGroup || channel->isPublic() || channel->isForum()))) {
			return;
		}
	}
	// The topic may be destroyed before the action is chosen.
	const auto topicRootId = topic ? topic->rootId() : MsgId();
	addCallback({
		.text = tr::ayu_RemoveMediaMenu(tr::now),
		.handler = [=] {
			if (sessionController->showFrozenError()) {
				return;
			}
			sessionController->show(Box(
				FillRemoveMediaBox,
				peerData,
				sessionController,
				topicRootId));
		},
		.icon = &st::menuIconClearAttention,
		.isAttention = true,
	});
}

void AddHistoryAction(not_null<Ui::PopupMenu*> menu, HistoryItem *item) {
	if (item->hideEditedBadge()) {
		return;
	}

	const auto edited = item->Get<HistoryMessageEdited>();
	if (!edited) {
		return;
	}

	const auto has = AyuMessages::hasRevisions(item);
	if (!has) {
		return;
	}

	const auto history = item->history();
	const auto itemId = item->fullId();

	menu->addAction(
		tr::ayu_EditsHistoryMenuText(tr::now),
		[=]
		{
			const auto current = history->owner().message(itemId);
			if (!current) {
				return;
			}
			if (const auto window = history->session().tryResolveWindow()) {
				window->showSection(
					std::make_shared<MessageHistory::SectionMemento>(current->history()->peer, current->fullId(), 0));
			}
		},
		&st::ayuEditsHistoryIcon);
}

void AddHideMessageAction(not_null<Ui::PopupMenu*> menu, HistoryItem *item) {
	const auto &settings = AyuSettings::getInstance();
	if (!needToShowItem(settings.showHideMessageInContextMenu())) {
		return;
	}

	if (item->history()->peer->isSelf()) {
		return;
	}

	const auto history = item->history();
	const auto owner = &history->owner();
	const auto itemId = item->fullId();
	menu->addAction(
		tr::ayu_ContextHideMessage(tr::now),
		[=]()
		{
			const auto current = owner->message(itemId);
			if (!current) {
				return;
			}
			const auto ids = owner->itemOrItsGroup(current);
			for (const auto &fullId : ids) {
				if (const auto item = owner->message(fullId)) {
					AyuState::hide(item);
					item->destroy();
				}
			}
			history->requestChatListMessage();
		},
		&st::menuIconClear);
}

void AddUserMessagesAction(not_null<Ui::PopupMenu*> menu, HistoryItem *item) {
	const auto &settings = AyuSettings::getInstance();
	if (!needToShowItem(settings.showUserMessagesInContextMenu())) {
		return;
	}

	if (!item->isHistoryEntry()) {
		return;
	}

	if (item->history()->peer->isChat() || item->history()->peer->isMegagroup()) {
		const auto history = item->history();
		const auto itemId = item->fullId();
		menu->addAction(
			tr::ayu_UserMessagesMenuText(tr::now),
			[=]
			{
				const auto current = history->owner().message(itemId);
				if (!current) {
					return;
				}
				if (const auto controller = history->session().tryResolveWindow()) {
					const auto peer = history->peer;
					const auto key = (peer && !peer->isUser())
										 ? current->topic()
										   ? Dialogs::Key{current->topic()}
										   : Dialogs::Key{history}
									 : Dialogs::Key{history};
					controller->searchInChat(key, current->from());
				}
			},
			&st::menuIconTTL);
	}
}

void AddMessageDetailsAction(not_null<Ui::PopupMenu*> menu, HistoryItem *item) {
	const auto &settings = AyuSettings::getInstance();
	if (!needToShowItem(settings.showMessageDetailsInContextMenu())) {
		return;
	}

	if (item->isLocal()) {
		return;
	}

	const auto view = item->mainView();
	const auto forwarded = item->Get<HistoryMessageForwarded>();
	const auto views = item->Get<HistoryMessageViews>();
	const auto media = item->media();

	const auto isSticker = media && media->document() && media->document()->sticker();

	const auto emojiPacks = HistoryView::CollectEmojiPacks(item, HistoryView::EmojiPacksSource::Message);
	auto containsSingleCustomEmojiPack = emojiPacks.size() == 1;
	if (!containsSingleCustomEmojiPack && emojiPacks.size() > 1) {
		const auto author = emojiPacks.front().id >> 32;
		auto sameAuthor = true;
		for (const auto &pack : emojiPacks) {
			if (pack.id >> 32 != author) {
				sameAuthor = false;
				break;
			}
		}

		containsSingleCustomEmojiPack = sameAuthor;
	}

	const auto isForwarded = forwarded && !forwarded->story && forwarded->psaType.isEmpty();

	const auto messageId = QString::number(item->id.bare);
	const auto messageDate = base::unixtime::parse(item->date());
	const auto messageEditDate = base::unixtime::parse(view ? view->displayedEditDate() : TimeId(0));

	const auto messageForwardedDate =
		isForwarded && forwarded
			? base::unixtime::parse(forwarded->originalDate)
			: QDateTime();

	const auto
		messageViews = item->hasViews() && item->viewsCount() > 0 ? QString::number(item->viewsCount()) : QString();
	const auto messageForwards = views && views->forwardsCount > 0 ? QString::number(views->forwardsCount) : QString();

	const auto mediaSize = media ? getMediaSize(item) : QString();
	const auto mediaMime = media ? getMediaMime(item) : QString();
	const auto mediaName = media ? getMediaName(item) : QString();
	const auto mediaResolution = media ? getMediaResolution(item) : QString();
	const auto mediaBitrate = media ? getMediaBitrate(item) : QString();
	const auto mediaDC = media ? getMediaDC(item) : QString();

	const auto hasAnyPostField =
		!messageViews.isEmpty() ||
		!messageForwards.isEmpty();

	const auto hasAnyMediaField =
		!mediaSize.isEmpty() ||
		!mediaMime.isEmpty() ||
		!mediaName.isEmpty() ||
		!mediaResolution.isEmpty() ||
		!mediaBitrate.isEmpty() ||
		!mediaDC.isEmpty();

	const auto callback = Ui::Menu::CreateAddActionCallback(menu);

	callback(Window::PeerMenuCallback::Args{
		.text = tr::ayu_MessageDetailsPC(tr::now),
		.handler = nullptr,
		.icon = &st::menuIconInfo,
		.fillSubmenu = [&](not_null<Ui::PopupMenu*> menu2)
		{
			if (hasAnyPostField) {
				if (!messageViews.isEmpty()) {
					menu2->addAction(Ui::ContextActionWithSubText(
						menu2->menu(),
						st::menuIconShowInChat,
						tr::ayu_MessageDetailsViewsPC(tr::now),
						messageViews
					));
				}

				if (!messageForwards.isEmpty()) {
					menu2->addAction(Ui::ContextActionWithSubText(
						menu2->menu(),
						st::menuIconViewReplies,
						tr::ayu_MessageDetailsSharesPC(tr::now),
						messageForwards
					));
				}

				menu2->addSeparator();
			}

			menu2->addAction(Ui::ContextActionWithSubText(
				menu2->menu(),
				st::menuIconInfo,
				QString("ID"),
				messageId
			));

			menu2->addAction(Ui::ContextActionWithSubText(
				menu2->menu(),
				st::menuIconSchedule,
				tr::ayu_MessageDetailsDatePC(tr::now),
				formatDateTime(messageDate)
			));

			if (view && view->displayedEditDate()) {
				menu2->addAction(Ui::ContextActionWithSubText(
					menu2->menu(),
					st::menuIconEdit,
					tr::ayu_MessageDetailsEditedDatePC(tr::now),
					formatDateTime(messageEditDate)
				));
			}

			if (isForwarded) {
				menu2->addAction(Ui::ContextActionWithSubText(
					menu2->menu(),
					st::menuIconTTL,
					tr::ayu_MessageDetailsForwardedDatePC(tr::now),
					formatDateTime(messageForwardedDate)
				));
			}

			if (media && hasAnyMediaField) {
				menu2->addSeparator();

				if (!mediaSize.isEmpty()) {
					menu2->addAction(Ui::ContextActionWithSubText(
						menu2->menu(),
						st::menuIconDownload,
						tr::ayu_MessageDetailsFileSizePC(tr::now),
						mediaSize
					));
				}

				if (!mediaMime.isEmpty()) {
					menu2->addAction(Ui::ContextActionWithSubText(
						menu2->menu(),
						st::menuIconShowAll,
						tr::ayu_MessageDetailsMimeTypePC(tr::now),
						mediaMime
					));
				}

				if (!mediaName.isEmpty()) {
					auto const shortified = mediaName.length() > 20 ? "…" + mediaName.right(20) : mediaName;

					menu2->addAction(Ui::ContextActionWithSubText(
						menu2->menu(),
						st::ayuEditsHistoryIcon,
						tr::ayu_MessageDetailsFileNamePC(tr::now),
						shortified,
						[=]
						{
							QGuiApplication::clipboard()->setText(mediaName);
						}
					));
				}

				if (!mediaResolution.isEmpty()) {
					menu2->addAction(Ui::ContextActionWithSubText(
						menu2->menu(),
						st::menuIconStats,
						tr::ayu_MessageDetailsResolutionPC(tr::now),
						mediaResolution
					));
				}

				if (!mediaBitrate.isEmpty()) {
					menu2->addAction(Ui::ContextActionWithSubText(
						menu2->menu(),
						st::menuIconSoundOn,
						tr::ayu_MessageDetailsBitratePC(tr::now),
						mediaBitrate
					));
				}

				const auto detailsIndex = int(menu2->actions().size());
				requestMediaDetails(item, crl::guard(menu2, [=](
						const AyuMetadata::MediaDetails &details) {
					auto index = detailsIndex;
					if (!details.platform.isEmpty()) {
						menu2->insertAction(index++, Ui::ContextActionWithSubText(
							menu2->menu(),
							st::menuIconDevices,
							tr::ayu_MessageDetailsPlatformPC(tr::now),
							details.platform));
					}
					if (const auto location = details.location) {
						const auto latitude = QString::number(
							location->latitude,
							'f',
							6);
						const auto longitude = QString::number(
							location->longitude,
							'f',
							6);
						menu2->insertAction(index, Ui::ContextActionWithSubText(
							menu2->menu(),
							st::menuIconAddress,
							tr::ayu_MessageDetailsLocationPC(tr::now),
							latitude + u", "_q + longitude,
							[=] {
								File::OpenUrl(
									u"https://maps.google.com/?q=%1,%2"_q.arg(
										latitude,
										longitude));
							}));
					}
				}), menu2->lifetime());

				if (!mediaDC.isEmpty()) {
					menu2->addAction(Ui::ContextActionWithSubText(
						menu2->menu(),
						st::menuIconBoosts,
						tr::ayu_MessageDetailsDatacenterPC(tr::now),
						mediaDC
					));
				}

				if (isSticker) {
					const auto authorId = getUserIdFromPackId(media->document()->sticker()->set.id);

					if (authorId != 0) {
						menu2->addAction(Ui::ContextActionStickerAuthor(
							menu2->menu(),
							&item->history()->session(),
							authorId
						));
					}
				}
			}

			if (containsSingleCustomEmojiPack) {
				const auto authorId = getUserIdFromPackId(emojiPacks.front().id);

				if (authorId != 0) {
					menu2->addAction(Ui::ContextActionStickerAuthor(
						menu2->menu(),
						&item->history()->session(),
						authorId
					));
				}
			}
		},
	});
}

void AddRepeatMessageAction(not_null<Ui::PopupMenu*> menu, HistoryItem *item, HistoryView::Context context) {
	const auto &settings = AyuSettings::getInstance();
	if (!needToShowItem(settings.showRepeatMessageInContextMenu())) {
		return;
	}

	if (!item || !item->isHistoryEntry() || item->isService() || item->isLocal() || !item->allowsForward() || item->id <= 0) {
		return;
	}

	const auto history = item->history();
	const auto peer = history->peer;
	if (!peer->isUser() && !peer->isChat() && !peer->isMegagroup() && !peer->isGigagroup()) {
		return;
	}

	const auto itemId = item->fullId();
	const auto session = &history->session();

	menu->addAction(
		tr::ayu_RepeatMessage(tr::now),
		[=]
		{
			const auto sendAs = (peer->isUser() || peer->isChat() || history->peer->isMonoforum())
				? nullptr
				: session->sendAsPeers().resolveChosen(peer).get();

			const auto inRepliesView = (context == HistoryView::Context::Replies);
			const auto shiftPressed = base::IsShiftPressed();

			const auto currentItem = history->owner().message(itemId);
			if (!currentItem) {
				return;
			}

			const auto replyTo = currentItem->replyTo();
			const auto hasReply = replyTo.messageId.msg != 0;

			const auto useNoQuote = shiftPressed || (inRepliesView && !history->peer->isForum());
			const auto preserveReply = inRepliesView ? hasReply : (hasReply && shiftPressed);

			auto action = Api::SendAction(
				history,
				Api::SendOptions{ .sendAs = sendAs });
			if (history->peer->amMonoforumAdmin()) {
				action.replyTo.monoforumPeerId = currentItem->sublistPeerId();
			}
			action.clearDraft = false;
			action.fromOutsideChat = true;
			const auto targetHistory = base::make_weak(action.history);
			const auto sourceSession = base::make_weak(session);

			applyGhostScheduling(session, action.options);

			if (currentItem->topic()) {
				action.replyTo.topicRootId = currentItem->topicRootId();
			}

			if (preserveReply) {
				action.replyTo.messageId = replyTo.messageId;
			}

			if (useNoQuote) {
				if (currentItem->richPage() && session->premium()) {
					if (preserveReply) {
						crl::async([=] {
							if (!sourceSession) {
								return;
							}
							AyuForward::forwardRichMessage(
								sourceSession,
								itemId,
								action,
								targetHistory);
						});
					} else {
						const auto forwardDraft = Data::ForwardDraft{
							.ids = MessageIdsList{ itemId },
							.options = Data::ForwardOptions::NoSenderNames,
						};
						auto resolvedDraft = history->resolveForwardDraft(forwardDraft);
						session->api().forwardMessages(
							std::move(resolvedDraft),
							action,
							[] {});
					}
				} else {
					auto message = ApiWrap::MessageToSend(action);
					const auto media = currentItem->media();
					if (!currentItem->originalText().text.isEmpty()) {
						message.textWithTags = {
							currentItem->originalText().text,
							TextUtilities::ConvertEntitiesToTextTags(
								currentItem->originalText().entities),
						};
					}
					// A link preview is a part of the text message.
					if (!media || media->webpage()) {
						session->api().sendMessage(std::move(message));
					} else if (const auto photo = media->photo()) {
						Api::SendExistingPhoto(std::move(message), photo);
					} else if (const auto document = media->document()) {
						Api::SendExistingDocument(std::move(message), document);
					} else {
						// Polls, contacts, locations and so on.
						session->api().forwardMessages(
							history->resolveForwardDraft(Data::ForwardDraft{
								.ids = MessageIdsList{ itemId },
								.options = Data::ForwardOptions::NoSenderNames,
							}),
							action,
							[] {});
					}
				}
			} else {
				const auto forwardDraft = Data::ForwardDraft{
					.ids = MessageIdsList{ itemId },
					.options = Data::ForwardOptions::PreserveInfo,
				};
				auto resolvedDraft = history->resolveForwardDraft(forwardDraft);
				const auto itemIds = history->owner().itemsToIds(
					resolvedDraft.items);
				const auto forwardOptions = resolvedDraft.options;

				if (AyuForward::isFullAyuForwardNeeded(currentItem)) {
					crl::async([=]
					{
						if (!sourceSession) {
							return;
						}
						AyuForward::forwardMessages(
							sourceSession,
							action,
							false,
							itemIds,
							forwardOptions,
							targetHistory);
					});
				} else if (AyuForward::isAyuForwardNeeded(currentItem)) {
					crl::async([=]
					{
						if (!sourceSession) {
							return;
						}
						AyuForward::intelligentForward(
							sourceSession,
							action,
							itemIds,
							forwardOptions,
							targetHistory);
					});
				} else {
					session->api().forwardMessages(std::move(resolvedDraft), action, [] {});
				}
			}
		},
		&st::ayuRepeatMenuIcon);
}

void AddReadUntilAction(not_null<Ui::PopupMenu*> menu, HistoryItem *item) {
	const auto group = item->history()->owner().groups().find(item);
	const auto readItem = group ? group->items.back().get() : item;
	if (!readItem->isHistoryEntry()
		|| readItem->isLocal()
		|| readItem->out()
		|| readItem->isDeleted()
		|| readItem->history()->peer->isSelf()) {
		return;
	}

	const auto &ghost = AyuSettings::ghost(&readItem->history()->session());
	if (ghost.shouldSendReadMessages(readItem->history()->peer)) {
		return;
	}
	const auto session = &readItem->history()->session();
	const auto itemId = readItem->fullId();

	menu->addAction(
		tr::ayu_ReadUntilMenuText(tr::now),
		crl::guard(session, [=] {
			const auto readItem = session->data().message(itemId);
			if (!readItem) {
				return;
			}
			const auto readContents = [&] {
				const auto media = readItem->media();
				return media
					&& media->ttlSeconds() <= 0
					&& !readItem->out();
			}();
			if (const auto topicRootId = readItem->forumTopicRootId()) {
				session->api().request(MTPmessages_ReadDiscussion(
					readItem->history()->peer->input(),
					MTP_int(topicRootId),
					MTP_int(itemId.msg)
				)).done([=](const MTPBool &result) {
					if (mtpIsTrue(result)) {
						AyuWorker::markAsOnline(session);
						session->data().updateRepliesReadTill({
							.id = FullMsgId(itemId.peer, topicRootId),
							.readTillId = itemId.msg,
						});
					}
				}).send();
			} else {
				readHistory(readItem);
			}
			if (readContents) {
				const auto ids = MTP_vector<MTPint>(1, MTP_int(itemId.msg));
				const auto peer = session->data().peer(itemId.peer);
				if (const auto channel = peer->asChannel()) {
					session->api().request(
						MTPchannels_ReadMessageContents(
							channel->inputChannel(),
							ids)).send();
				} else {
					session->api().request(
						MTPmessages_ReadMessageContents(ids)
					).done(crl::guard(session, [=](const MTPmessages_AffectedMessages &result) {
						session->api().applyAffectedMessages(
							session->data().peer(itemId.peer),
							result);
					})).send();
				}
				if (const auto current = session->data().message(itemId)) {
					current->markContentsRead();
				}
			}
		}),
		&st::menuIconShowInChat);
}

void AddBurnAction(not_null<Ui::PopupMenu*> menu, HistoryItem *item) {
	if (!item->media() || item->media()->ttlSeconds() <= 0 || item->out() ||
		!item->hasUnreadMediaFlag()) {
		return;
	}
	const auto session = &item->history()->session();
	const auto itemId = item->fullId();

	menu->addAction(
		tr::ayu_ExpireMediaContextMenuText(tr::now),
		crl::guard(session, [=] {
			const auto item = session->data().message(itemId);
			if (!item
				|| !item->media()
				|| (item->media()->ttlSeconds() <= 0)
				|| item->out()
				|| !item->hasUnreadMediaFlag()) {
				return;
			}
			const auto ids = MTP_vector<MTPint>(1, MTP_int(itemId.msg));

			session->api().request(MTPmessages_ReadMessageContents(
					ids
				)).done(crl::guard(session, [=](const MTPmessages_AffectedMessages &result) {
					session->api().applyAffectedMessages(
						session->data().peer(itemId.peer),
						result);
					if (const auto current = session->data().message(itemId)) {
						current->markContentsRead();
					}
				})).send();
		}),
		&st::menuIconTTL);
}

void AddCreateFilterAction(not_null<Ui::PopupMenu*> menu,
						   not_null<Window::SessionController*> controller,
						   HistoryItem *item,
						   const QString &selectedText) {
	const auto &settings = AyuSettings::getInstance();
	if (!needToShowItem(settings.showAddFilterInContextMenu()) || !settings.filtersEnabled()) {
		return;
	}

	if (!item || selectedText.isEmpty()) {
		return;
	}
	const auto dialogId = getDialogIdFromPeer(item->history()->peer);

	menu->addAction(
		tr::ayu_RegexFilterQuickAdd(tr::now),
		crl::guard(controller, [=] {
			RegexFilter filter;
			filter.text = FiltersController::EscapePattern(
				selectedText.toStdString());
			filter.enabled = true;
			filter.caseInsensitive = true;
			filter.reversed = false;

			controller->show(Settings::RegexEditBox(&filter, {}, dialogId, true));
		}),
		&st::menuIconAddToFolder);
}

} // namespace AyuUi
