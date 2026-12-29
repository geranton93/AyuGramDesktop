// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "ayu/ayu_infra.h"

#include "ayu/ayu_lang.h"
#include "ayu/ayu_settings.h"
#include "ayu/ayu_ui_settings.h"
#include "ayu/ayu_worker.h"
#include "ayu/data/ayu_database.h"
#include "ayu/features/stt/stt_transcribe_provider.h"
#include "ayu/ui/ayu_logo.h"
#include "base/call_delayed.h"
#include "core/application.h"
#include "core/core_screenshot_protection.h"
#include "features/translator/ayu_translator.h"
#include "lang/lang_instance.h"
#include "lang_auto.h"
#include "ui/chat/chat_style_radius.h"
#include "ui/toast/toast.h"
#include "utils/rc_manager.h"

#ifdef Q_OS_WIN
#include "ayu/utils/windows_utils.h"
#endif

namespace AyuInfra {
namespace {

constexpr auto kArchiveCheckDelay = 10 * crl::time(1000);

} // namespace

void initLang() {
	AyuLanguage::init();
}

void initUiSettings() {
	const auto &settings = AyuSettings::getInstance();

	AyuUiSettings::setMonoFont(settings.monoFont());
	AyuUiSettings::setWideMultiplier(settings.wideMultiplier());
	AyuUiSettings::setMaterialSwitches(settings.materialSwitches());
	AyuUiSettings::setAvatarCorners(settings.avatarCorners());
	Ui::SetAppliedBubbleRadius(settings.messageBubbleRadius());
}

void initDatabase() {
	AyuDatabase::initialize();

	// Reading the whole file should not compete with the launch.
	base::call_delayed(kArchiveCheckDelay, &Core::App(), [] {
		AyuDatabase::checkForDamage([] {
			Ui::Toast::Show(tr::ayu_ArchiveDamaged(tr::now));
		});
	});
}

void initWorker() {
	AyuWorker::initialize();
}

void initRCManager() {
	RCManager::getInstance().start();
}

void initTranslator() {
	Ayu::Translator::TranslateManager::init();
}

void initIcon() {
#ifdef Q_OS_WIN
	AyuAssets::loadAppIco();
	reloadAppIconFromTaskBar();
#endif
}

void initStreamerMode() {
	static auto lifetime = rpl::lifetime();
	lifetime.destroy();
	const auto protection = &Core::App().screenshotProtection();
	AyuSettings::getInstance().streamerModeValue(
	) | rpl::on_next(crl::guard(protection, [=](bool enabled) {
		protection->setStreamerMode(enabled);
	}), lifetime);
}

void init() {
	initLang();
	initDatabase();
	initUiSettings();
	initIcon();
	initWorker();
	initRCManager();
	initTranslator();
	initStreamerMode();
	crl::async([] { Ayu::STT::RemoveStaleTemporaryFiles(); });
}

}
