#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

#include "classic.hpp"
#include "document.hpp"
#include "export_file.hpp"
#include "registry.hpp"

// [snippet:plugin]
// A format added from outside: only the title and the headings.
// It is written in main.cpp, not in exporters.hpp or registry.cpp, to
// stand for a plugin: a new class derived from Exporter, which reaches
// the app only through registry.add below.
class OutlineExporter final : public Exporter {
public:
    std::string render(const Document& document) const override {
        std::string out = document.title + '\n';
        for (const Section& section : document.sections) {
            out += "- " + section.heading + '\n';
        }
        return out;
    }
};
// [/snippet:plugin]

int main() {
    // [snippet:usage]
    // A document built with nested braces: the title, then a list of
    // sections, each a heading and a list of paragraphs. "Goals" has two
    // paragraphs (the second has a < and an & for the HTML to escape);
    // "Risks" has one.
    const Document notes{"Q3 plan",
                         {{"Goals", {"Ship the export feature.", "Keep load time < 2 s & fix crashes."}},
                          {"Risks", {"Two people on leave in August."}}}};
    // The app owns its registry: an ordinary local object, not a global.
    // Not const, because a format is added to it further down.
    ExporterRegistry registry = standard_exporters();

    // The command line's path (a format name), then the dialog's path (a
    // file name). Both go through the same registry.
    std::cout << export_as(registry, notes, "md") << "---\n";
    std::cout << export_to_file_name(registry, notes, "out/notes.html") << "---\n";
    // "pdf" is not registered, so make throws before anything is
    // rendered; the catch prints the message, which lists the formats.
    try {
        export_to_file_name(registry, notes, "notes.pdf");
    } catch (const std::invalid_argument& error) {
        std::cout << "error: " << error.what() << "\n---\n";
    }

    // The plugin's one line: a new row in the table. No exporting code
    // changed, yet a file name ending in .outline now works.
    registry.add("outline", [] { return std::make_unique<OutlineExporter>(); });
    std::cout << export_to_file_name(registry, notes, "notes.outline") << "---\n";
    // [/snippet:usage]

    // [snippet:classic-usage]
    // The classic form: choosing the subclass chooses the exporter.
    // write adds the About section to a copy, so `notes` is unchanged.
    const MarkdownReportWriter writer;
    std::cout << writer.write(notes, "Sam");
    // [/snippet:classic-usage]
}
