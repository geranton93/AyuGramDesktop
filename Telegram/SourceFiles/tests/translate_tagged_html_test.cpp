#include "ayu/features/translator/tagged_html.h"

#include <cstdio>
#include <cstdlib>

namespace {

using namespace Ayu::Translator::Html;

void Require(bool condition, const char *what) {
	if (!condition) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		std::abort();
	}
}

[[nodiscard]] QString Part(const TaggedText &text, int index) {
	const auto &span = text.spans[index];
	return text.text.mid(span.offset, span.length);
}

void RoundTrip(const TaggedText &source, const char *what) {
	const auto result = DecodeTagged(EncodeTagged(source), source);
	Require(result.text == source.text, what);
	for (const auto &span : source.spans) {
		// Overlapping spans may come back in several parts.
		auto length = 0;
		for (const auto &found : result.spans) {
			if (found.id == span.id) {
				Require(found.offset >= span.offset
					&& found.offset + found.length
						<= span.offset + span.length
					&& found.untranslated == span.untranslated, what);
				length += found.length;
			}
		}
		Require(length == span.length, what);
	}
}

} // namespace

int main() {
	const auto plain = TaggedText{ QStringLiteral("a < b & c > \"d\"\n\ne") };
	Require(
		EncodeTagged(plain)
			== QStringLiteral("a &lt; b &amp; c &gt; &quot;d&quot;<br><br>e"),
		"escaping");
	RoundTrip(plain, "plain");
	RoundTrip({}, "empty");
	const auto indented = TaggedText{ QStringLiteral("a\n    b\n\tc\n\n d") };
	RoundTrip(indented, "indents");
	Require(DecodeTagged(
		QStringLiteral("a<br> b<br> c<br><br> d"),
		indented).text == indented.text, "collapsed indents");
	Require(DecodeTagged(
		QStringLiteral("a<br> b"),
		indented).text == QStringLiteral("a\nb"), "other line count");

	const auto text = QStringLiteral("0123456789");
	RoundTrip({ text, { { 2, 6, 0 }, { 4, 2, 1 } } }, "nested");
	RoundTrip({ text, { { 2, 4, 0 }, { 4, 4, 1 } } }, "overlapping");
	RoundTrip({ text, { { 0, 10, 0 }, { 0, 10, 1 } } }, "same range");
	RoundTrip({ text, { { 0, 2, 0 }, { 2, 3, 1, true } } }, "adjacent");
	RoundTrip({ text, { { 1, 6, 0 }, { 3, 2, 1, true } } }, "code inside");

	Require(
		EncodeTagged({ text, { { -1, 3, 0 }, { 8, 9, 1 }, { 3, 0, 2 } } })
			== text,
		"wrong ranges are skipped");

	// The answer of the service to "Hello big world, see this nice link".
	const auto source = TaggedText{
		QStringLiteral("Hello big world, see this nice link int main = 1;"),
		{ { 6, 3, 0 }, { 21, 14, 1 }, { 26, 4, 2 }, { 36, 13, 3, true } },
	};
	const auto translated = DecodeTagged(QStringLiteral(
		"Hallo <span id=\"0\">gro\u00DFe</span> Welt, schau dir "
		"<span id=\"1\">diesen <span id=\"2\">netten</span> Link</span> an"
		"<br> <span translate=\"no\" id=\"3\">int  main=1 ;</span>"), source);
	Require(translated.text == QStringLiteral(
		"Hallo gro\u00DFe Welt, schau dir diesen netten Link an\n"
		"int main = 1;"), "translated text");
	Require(translated.spans.size() == 4, "translated spans");
	for (auto i = 0; i != 4; ++i) {
		Require(translated.spans[i].id == i, "translated ids");
	}
	Require(Part(translated, 0) == QStringLiteral("gro\u00DFe"), "bold");
	Require(Part(translated, 1) == QStringLiteral("diesen netten Link"), "link");
	Require(Part(translated, 2) == QStringLiteral("netten"), "nested");
	Require(Part(translated, 3) == QStringLiteral("int main = 1;"), "code");

	const auto broken = DecodeTagged(QStringLiteral(
		"x &#39;&#x1F600;&bad; & 1 < 2 <b>y</b></span>"
		"<span id=\"77\">z</span><span id=\"0\">w"), source);
	Require(broken.text == QStringLiteral(
		"x '\U0001F600&bad; & 1 < 2 yzw"), "broken html");
	Require(broken.spans.size() == 1 && Part(broken, 0) == "w", "unclosed");
	std::puts("translate_tagged_html_test: encoding, nesting, translated and "
		"broken html passed");
}
