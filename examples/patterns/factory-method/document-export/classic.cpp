#include "classic.hpp"

#include <memory>
#include <string>

#include "exporters.hpp"

// [snippet:classic-impl]
// The shared steps. Only step 3 differs between subclasses.
std::string ReportWriter::write(const Document& document, const std::string& author) const {
    // 1. Copy the document (its title and every section and paragraph).
    Document report = document;  // a copy: the caller's document is not changed
    // 2. Append one more section. The braces make a temporary Section
    // (heading "About this report", and a list of one paragraph,
    // "Written by <author>."), which push_back then moves into the vector.
    report.sections.push_back({"About this report", {"Written by " + author + "."}});
    // 3. The factory method. This is a virtual call, so it runs the
    // create_exporter of the object's real class: a MarkdownReportWriter
    // gets a MarkdownExporter. write itself never names a concrete class.
    const std::unique_ptr<Exporter> exporter = create_exporter();
    // 4. Render the copy. The exporter and the copy are destroyed when
    // write returns; only the text is kept.
    return exporter->render(report);
}

std::unique_ptr<Exporter> MarkdownReportWriter::create_exporter() const {
    return std::make_unique<MarkdownExporter>();
}

std::unique_ptr<Exporter> HtmlReportWriter::create_exporter() const {
    return std::make_unique<HtmlExporter>();
}
// [/snippet:classic-impl]
