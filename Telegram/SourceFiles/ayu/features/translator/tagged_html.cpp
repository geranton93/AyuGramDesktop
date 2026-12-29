// This is the source code of AyuGram for Desktop.
// Copyright @Radolyn, 2026
#include "ayu/features/translator/tagged_html.h"

#include <algorithm>

namespace Ayu::Translator::Html {
namespace {

[[nodiscard]] QString Escaped(QStringView text) {
	return text.toString().toHtmlEscaped().replace(
		QChar('\n'),
		QStringLiteral("<br>"));
}

[[nodiscard]] QString OpenTag(const TaggedSpan &span) {
	return QStringLiteral("<span id=\"%1\"%2>").arg(
		QString::number(span.id),
		span.untranslated ? QStringLiteral(" translate=\"no\"") : QString());
}

// Decodes one character reference at the position and moves past it.
[[nodiscard]] QString TakeReference(const QString &html, int &position) {
	constexpr auto kMaxLength = 10;
	const auto end = html.indexOf(QChar(';'), position);
	if (end > position && end - position <= kMaxLength) {
		const auto name = html.mid(position + 1, end - position - 1);
		auto result = QString();
		if (name.startsWith(QChar('#'))) {
			const auto hex = name.mid(1).startsWith(
				QChar('x'),
				Qt::CaseInsensitive);
			auto ok = false;
			const auto code = name.mid(hex ? 2 : 1).toUInt(&ok, hex ? 16 : 10);
			if (ok
				&& code > 0
				&& code <= 0x10FFFF
				&& !(code >= 0xD800 && code < 0xE000)) {
				const auto ucs4 = char32_t(code);
				result = QString::fromUcs4(&ucs4, 1);
			}
		} else if (name == QStringLiteral("amp")) {
			result = QChar('&');
		} else if (name == QStringLiteral("lt")) {
			result = QChar('<');
		} else if (name == QStringLiteral("gt")) {
			result = QChar('>');
		} else if (name == QStringLiteral("quot")) {
			result = QChar('"');
		} else if (name == QStringLiteral("apos")) {
			result = QChar('\'');
		} else if (name == QStringLiteral("nbsp")) {
			result = QChar(QChar::Nbsp);
		}
		if (!result.isEmpty()) {
			position = end + 1;
			return result;
		}
	}
	++position;
	return QString(QChar('&'));
}

// The id in a tag like <span id="12">, or -1.
[[nodiscard]] int TagId(const QString &tag) {
	const auto key = QStringLiteral(" id=");
	const auto from = tag.indexOf(key, 0, Qt::CaseInsensitive);
	if (from < 0) {
		return -1;
	}
	auto digits = QString();
	for (auto i = from + int(key.size()); i != tag.size(); ++i) {
		const auto ch = tag[i];
		if (ch >= QChar('0') && ch <= QChar('9')) {
			digits.append(ch);
		} else if (!digits.isEmpty()
			|| (ch != QChar('"') && ch != QChar('\''))) {
			break;
		}
	}
	auto ok = false;
	const auto result = digits.toInt(&ok);
	return ok ? result : -1;
}

// The translation collapses the spaces that lines start with.
[[nodiscard]] std::vector<QString> Indents(const QString &text) {
	auto result = std::vector<QString>();
	for (const auto &line : text.split(QChar('\n'))) {
		auto length = 0;
		while (length < line.size()
			&& (line[length] == QChar(' ') || line[length] == QChar('\t'))) {
			++length;
		}
		result.push_back(line.left(length));
	}
	return result;
}

} // namespace

QString EncodeTagged(const TaggedText &source) {
	const auto size = int(source.text.size());
	auto spans = source.spans;
	spans.erase(std::remove_if(spans.begin(), spans.end(), [&](
			const TaggedSpan &span) {
		return span.offset < 0
			|| span.length <= 0
			|| span.offset >= size
			|| span.length > size - span.offset;
	}), spans.end());
	std::stable_sort(spans.begin(), spans.end(), [](
			const TaggedSpan &a,
			const TaggedSpan &b) {
		return (a.offset != b.offset)
			? (a.offset < b.offset)
			: (a.length > b.length);
	});

	const auto view = QStringView(source.text);
	auto result = QString();
	auto opened = std::vector<TaggedSpan>();
	auto next = spans.begin();
	auto position = 0;
	const auto closeEnded = [&] {
		const auto ended = [&](const TaggedSpan &span) {
			return span.offset + span.length <= position;
		};
		const auto first = std::find_if(opened.begin(), opened.end(), ended);
		for (auto i = first; i != opened.end(); ++i) {
			result += QStringLiteral("</span>");
		}
		// Spans that only overlap are not nested, continue them in a new tag.
		const auto rest = std::remove_if(first, opened.end(), ended);
		opened.erase(rest, opened.end());
		for (auto i = first; i != opened.end(); ++i) {
			result += OpenTag(*i);
		}
	};
	while (position < size) {
		closeEnded();
		auto untranslatedTill = position;
		while (next != spans.end() && next->offset <= position) {
			const auto span = *next++;
			if (span.offset < position) {
				continue; // Started inside of an untranslated one.
			}
			result += OpenTag(span);
			if (span.untranslated) {
				untranslatedTill = position + span.length;
				result += Escaped(view.mid(position, span.length));
				result += QStringLiteral("</span>");
				break;
			}
			opened.push_back(span);
		}
		if (untranslatedTill > position) {
			position = untranslatedTill;
			continue;
		}
		auto till = (next != spans.end()) ? next->offset : size;
		for (const auto &span : opened) {
			till = std::min(till, span.offset + span.length);
		}
		result += Escaped(view.mid(position, till - position));
		position = till;
	}
	for (auto i = opened.size(); i != 0; --i) {
		result += QStringLiteral("</span>");
	}
	return result;
}

TaggedText DecodeTagged(const QString &html, const TaggedText &source) {
	struct Open {
		const TaggedSpan *span = nullptr;
		int offset = 0;
	};
	auto result = TaggedText();
	auto opened = std::vector<Open>();
	auto restored = std::vector<int>();
	auto skipSpaces = false;
	auto line = 0;
	const auto indents = Indents(source.text);
	const auto sameLines = html.count(
		QStringLiteral("<br"),
		Qt::CaseInsensitive) + 1 == int(indents.size());
	const auto find = [&](int id) -> const TaggedSpan* {
		const auto i = std::find_if(
			source.spans.begin(),
			source.spans.end(),
			[&](const TaggedSpan &span) { return span.id == id; });
		return (i != source.spans.end()) ? &*i : nullptr;
	};
	const auto close = [&] {
		const auto last = opened.back();
		opened.pop_back();
		if (!last.span) {
			return;
		}
		if (last.span->untranslated) {
			const auto id = last.span->id;
			result.text.truncate(last.offset);
			if (std::find(restored.begin(), restored.end(), id)
				!= restored.end()) {
				return;
			}
			restored.push_back(id);
			result.text += QStringView(source.text).mid(
				last.span->offset,
				last.span->length);
		}
		const auto length = int(result.text.size()) - last.offset;
		if (length > 0) {
			auto span = *last.span;
			span.offset = last.offset;
			span.length = length;
			result.spans.push_back(span);
		}
	};
	const auto size = int(html.size());
	for (auto position = 0; position < size;) {
		const auto ch = html[position];
		if (ch == QChar('<')
			&& position + 1 < size
			&& (html[position + 1].isLetter()
				|| html[position + 1] == QChar('/'))) {
			const auto end = html.indexOf(QChar('>'), position);
			if (end > 0) {
				const auto tag = html.mid(position + 1, end - position - 1);
				position = end + 1;
				if (tag.startsWith(
						QStringLiteral("br"),
						Qt::CaseInsensitive)) {
					result.text += QChar('\n');
					++line;
					if (sameLines) {
						result.text += indents[line];
					}
					skipSpaces = true;
				} else if (tag.startsWith(
						QStringLiteral("span"),
						Qt::CaseInsensitive)) {
					opened.push_back({
						find(TagId(tag)),
						int(result.text.size()),
					});
				} else if (tag.startsWith(
						QStringLiteral("/span"),
						Qt::CaseInsensitive) && !opened.empty()) {
					close();
				}
				continue;
			}
		}
		if (skipSpaces && (ch == QChar(' ') || ch == QChar('\t'))) {
			++position;
			continue;
		}
		skipSpaces = false;
		if (ch == QChar('&')) {
			result.text += TakeReference(html, position);
		} else {
			result.text += ch;
			++position;
		}
	}
	while (!opened.empty()) {
		close();
	}
	std::stable_sort(result.spans.begin(), result.spans.end(), [](
			const TaggedSpan &a,
			const TaggedSpan &b) {
		return (a.offset != b.offset)
			? (a.offset < b.offset)
			: (a.length > b.length);
	});
	return result;
}

} // namespace Ayu::Translator::Html
