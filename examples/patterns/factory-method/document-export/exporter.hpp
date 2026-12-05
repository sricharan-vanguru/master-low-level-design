#pragma once

#include <string>

#include "document.hpp"

// [snippet:exporter]
// The product: turns a document into the contents of one kind of file.
// Every format (text, Markdown, HTML, ...) is a class derived from this
// one, so code that only needs "some exporter" can hold an Exporter and
// call render without knowing which format it has.
class Exporter {
public:
    // Virtual, so that deleting a derived exporter through a
    // std::unique_ptr<Exporter> runs the derived class's destructor too.
    virtual ~Exporter() = default;
    // The one job: the whole file's contents, as text, for `document`.
    // `= 0` makes it pure virtual: Exporter has no render of its own, so
    // it is abstract (no plain Exporter object can exist) and every
    // concrete format must write one. `const`: rendering changes nothing,
    // so one exporter can render any number of documents.
    virtual std::string render(const Document& document) const = 0;

protected:
    // Protected: only derived classes can use these. Outside code cannot
    // create a bare Exporter, or copy or assign one through an Exporter&,
    // which would copy only the base part of a derived object (slicing).
    // The derived classes can still be copied as themselves.
    Exporter() = default;
    Exporter(const Exporter&) = default;  // protected: no copying through a base reference
    Exporter& operator=(const Exporter&) = default;
};
// [/snippet:exporter]
