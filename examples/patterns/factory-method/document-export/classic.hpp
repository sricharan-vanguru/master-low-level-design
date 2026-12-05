#pragma once

#include <memory>
#include <string>

#include "document.hpp"
#include "exporter.hpp"

// [snippet:classic]
// The classic form: a base class does shared work and asks its
// subclasses, through a virtual function, for the object it needs.
// Here the shared work is "add an About section and render", and the
// object it needs is an Exporter; which kind is up to the subclass.
class ReportWriter {
public:
    virtual ~ReportWriter() = default;
    // `= delete`: writers cannot be copied or assigned. They are used
    // through a base class, where copying would slice (see the idiom
    // reference on = default and = delete).
    ReportWriter(const ReportWriter&) = delete;
    ReportWriter& operator=(const ReportWriter&) = delete;

    // Adds an "About this report" section, then renders the result.
    // Not virtual: every writer does the same steps, in the same order.
    // The caller's `document` is read only; the section goes on a copy.
    std::string write(const Document& document, const std::string& author) const;

protected:
    // Protected: only a derived writer can be created, never a bare
    // ReportWriter (which is abstract anyway, because of the `= 0` below).
    ReportWriter() = default;

private:
    // Private and virtual: write() calls it, and a subclass overrides it,
    // but no outside code can call it. Each call returns a new exporter
    // that the caller (write) owns.
    virtual std::unique_ptr<Exporter> create_exporter() const = 0;  // the factory method
};

// A writer whose reports come out as Markdown. Its only job is to answer
// create_exporter; it inherits write unchanged.
class MarkdownReportWriter final : public ReportWriter {
private:
    std::unique_ptr<Exporter> create_exporter() const override;
};

// The same for HTML.
class HtmlReportWriter final : public ReportWriter {
private:
    std::unique_ptr<Exporter> create_exporter() const override;
};
// [/snippet:classic]
