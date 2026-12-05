#include "make_exporter.hpp"

#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

#include "exporters.hpp"

// [snippet:factory-function-impl]
// One `if` per format, each returning at once. A string_view compares
// with a string literal character by character, so `format == "txt"`
// means "is the text exactly txt?" (case matters: "TXT" is not "txt").
std::unique_ptr<Exporter> make_exporter(std::string_view format) {
    if (format == "txt") {
        // Creates a TextExporter; the returned unique_ptr<TextExporter>
        // converts to the unique_ptr<Exporter> the function promises.
        return std::make_unique<TextExporter>();
    }
    if (format == "md") {
        return std::make_unique<MarkdownExporter>();
    }
    if (format == "html") {
        return std::make_unique<HtmlExporter>();
    }
    // Only reached if no `if` matched. std::string{format} copies the view
    // into a real string, so `+` can join it with the other text. The list
    // of supported formats is typed by hand here: a second copy of the
    // `if` chain above, which must be kept in step with it.
    throw std::invalid_argument{"unknown format '" + std::string{format} +
                                "'; supported: html, md, txt"};
}
// [/snippet:factory-function-impl]
