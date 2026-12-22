// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026

#pragma once

#include "base/timer.h"

#include <deque>
#include <functional>
#include <vector>
#include <atomic>
#include <QtCore/QMutex>
#include <QtCore/QString>

struct whisper_context;

namespace Ayu::STT {

class WhisperService {
public:
	static WhisperService &instance();

	void transcribeOnDemand(
		const QString &filePath,
		const QString &modelPath,
		qint64 modelSize,
		const QString &modelSha256,
		const QString &language,
		std::function<void(QString)> callback,
		std::function<bool()> cancelled = {});
	void scheduleFreeContext();
	void freeContext();
	bool isQuitPrevent();

private:
	struct PendingJob {
		QString filePath;
		QString modelPath;
		qint64 modelSize = 0;
		QString modelSha256;
		QString language;
		std::function<void(QString)> callback;
		std::function<bool()> cancelled;
	};

	WhisperService();
	void startPendingJob();
	void failPendingJobs();
	void releaseContext(whisper_context *context);

	QMutex _ctxMutex;
	whisper_context *_cachedCtx = nullptr; // guarded by _ctxMutex
	QString _cachedModelPath; // guarded by _ctxMutex
	std::atomic<int> _activeJobs = 0;
	std::deque<PendingJob> _pendingJobs; // main thread only
	base::Timer _idleTimer; // main thread only
	std::atomic_bool _freeInFlight = false;
};

} // namespace Ayu::STT
