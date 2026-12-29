// This is the source code of AyuGram for Desktop.
// Copyright @Radolyn, 2026
#pragma once

#include <QtCore/QString>
#include <QtCore/QStringList>

#include <vector>

namespace Ayu::Translator::Html {

// A part of the text that should be found again after the translation.
struct TaggedSpan {
	int offset = 0;
	int length = 0;
	int id = 0;
	bool untranslated = false; // Code and the like, returned as it was.
};

struct TaggedText {
	QString text;
	std::vector<TaggedSpan> spans;
};

// Every span becomes a <span id="..."> tag around its text.
[[nodiscard]] QString EncodeTagged(const TaggedText &source);

// Finds the spans of the source in the translated HTML. The translation may
// reorder, split or lose them.
[[nodiscard]] TaggedText DecodeTagged(
	const QString &html,
	const TaggedText &source);

} // namespace Ayu::Translator::Html
