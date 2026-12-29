// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "ayu/features/translator/html_parser.h"

#include "ayu/features/translator/tagged_html.h"

namespace Ayu::Translator::Html {
namespace {

// Everything else is found in the translated text again.
[[nodiscard]] bool KeepEntity(EntityType type) {
	switch (type) {
	case EntityType::CustomUrl:
	case EntityType::MentionName:
	case EntityType::CustomEmoji:
	case EntityType::Bold:
	case EntityType::Semibold:
	case EntityType::Italic:
	case EntityType::Underline:
	case EntityType::StrikeOut:
	case EntityType::Code:
	case EntityType::Pre:
	case EntityType::Blockquote:
	case EntityType::Spoiler:
	case EntityType::Subscript:
	case EntityType::Superscript:
	case EntityType::Marked:
		return true;
	default:
		return false;
	}
}

[[nodiscard]] TaggedText Tagged(const TextWithEntities &text) {
	auto result = TaggedText{ .text = text.text };
	for (auto i = 0; i != int(text.entities.size()); ++i) {
		const auto &entity = text.entities[i];
		const auto type = entity.type();
		if (KeepEntity(type)) {
			result.spans.push_back({
				.offset = entity.offset(),
				.length = entity.length(),
				.id = i,
				.untranslated = (type == EntityType::CustomEmoji)
					|| (type == EntityType::Code)
					|| (type == EntityType::Pre),
			});
		}
	}
	return result;
}

void Finalize(TextWithEntities &result) {
	// links parsing doesn't work actually as it's not even accounted in ParseEntities
	// todo: find a way to parse links
	TextUtilities::ApplyServerCleaning(result);
	TextUtilities::ParseEntities(result, TextParseLinks | TextParseMentions | TextParseHashtags | TextParseBotCommands);
	TextUtilities::Trim(result);
}

} // namespace

// yandex messes up HTML badly, so formatting removed for now

QString entitiesToHtml(const TextWithEntities &text) {
	return text.text;
}

TextWithEntities htmlToEntities(const QString &text) {
	TextWithEntities result = {.text = text};
	Finalize(result);
	return result;
}

QString toTaggedHtml(const TextWithEntities &text) {
	return EncodeTagged(Tagged(text));
}

TextWithEntities fromTaggedHtml(
		const QString &html,
		const TextWithEntities &source) {
	auto decoded = DecodeTagged(html, Tagged(source));
	auto result = TextWithEntities{ .text = std::move(decoded.text) };
	for (const auto &span : decoded.spans) {
		const auto &entity = source.entities[span.id];
		result.entities.push_back(EntityInText(
			entity.type(),
			span.offset,
			span.length,
			entity.data()));
	}
	Finalize(result);
	return result;
}

}
