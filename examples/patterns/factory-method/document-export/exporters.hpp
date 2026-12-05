#pragma once

#include <string>

#include "document.hpp"
#include "exporter.hpp"

// [snippet:exporters]
// The three concrete products, one class per format. Each overrides
// render and nothing else. `final` means no class can derive from them;
// `override` asks the compiler to check that render really matches the
// virtual function in Exporter (see the idiom reference on interfaces).
// They have no data members, so creating one costs almost nothing.

// Plain text: the title underlined with '=' signs, then each heading and
// its paragraphs on their own lines.
class TextExporter final : public Exporter {
public:
    std::string render(const Document& document) const override;
};

// Markdown: "# title", "## heading" for each section, and a blank line
// before each paragraph.
class MarkdownExporter final : public Exporter {
public:
    std::string render(const Document& document) const override;
};

// HTML: an <h1> for the title, an <h2> per heading, and a paragraph
// element per paragraph, one per line. The characters
// & < > and " in the text are escaped (& becomes &amp;, and so on), so the
// document's text cannot be mistaken for HTML tags.
class HtmlExporter final : public Exporter {
public:
    std::string render(const Document& document) const override;
};
// [/snippet:exporters]
