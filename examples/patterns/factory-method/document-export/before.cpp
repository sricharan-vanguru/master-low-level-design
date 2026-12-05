#include "before.hpp"

#include <memory>
#include <stdexcept>
#include <string>

#include "exporters.hpp"

namespace before {

// [snippet:before]
// The command-line tool's export: `format` is the word the user typed
// ("txt", "md", or "html"). Picks the exporter class itself, renders,
// and returns the text. Throws std::invalid_argument for any other word,
// with a message that does not say which formats would have worked.
std::string export_for_command_line(const Document& document, const std::string& format) {
    // Starts empty (a null pointer); one branch below fills it with a new
    // exporter. std::unique_ptr owns that object and deletes it when this
    // function ends. std::make_unique<T>() creates a T and returns it in a
    // unique_ptr; assigning a unique_ptr<TextExporter> to a
    // unique_ptr<Exporter> is allowed because TextExporter is an Exporter.
    std::unique_ptr<Exporter> exporter;
    if (format == "txt") {
        exporter = std::make_unique<TextExporter>();
    } else if (format == "md") {
        exporter = std::make_unique<MarkdownExporter>();
    } else if (format == "html") {  // added last month, here only
        exporter = std::make_unique<HtmlExporter>();
    } else {
        throw std::invalid_argument{"unknown format: " + format};
    }
    // `->` calls render on the object the pointer owns. It is a virtual
    // call, so the chosen class's render runs.
    return exporter->render(document);
}

// The "Save as" dialog's export: the format comes from the end of the
// file name. The same choice as above, written a second time, and the two
// copies already disagree: this one knows "markdown" but not "html", and
// it never throws, because anything it does not recognise becomes text.
std::string export_for_save_dialog(const Document& document, const std::string& file_name) {
    // rfind finds the LAST '.', so "a.tar.gz" gives "gz". It returns
    // std::string::npos ("not found") when there is no dot; the `?:` then
    // uses an empty extension. substr(dot + 1) is everything after the dot.
    const auto dot = file_name.rfind('.');
    const std::string extension = dot == std::string::npos ? "" : file_name.substr(dot + 1);
    std::unique_ptr<Exporter> exporter;
    if (extension == "md" || extension == "markdown") {
        exporter = std::make_unique<MarkdownExporter>();
    } else {
        exporter = std::make_unique<TextExporter>();  // anything else is saved as text
    }
    return exporter->render(document);
}
// [/snippet:before]

}  // namespace before
