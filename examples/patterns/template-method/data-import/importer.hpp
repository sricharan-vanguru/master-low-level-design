#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

#include "member.hpp"

// [snippet:importer]
// The template method: run() fixes the steps of every import, in order.
// A format supplies only the steps that differ.
// Importer is abstract: it has pure virtual functions (the `= 0` ones), so
// no plain Importer can be made. A format is a class derived from it that
// fills in those steps, such as CsvImporter.
class Importer {
public:
    // Virtual, so that deleting a format through an Importer pointer (for
    // example a std::unique_ptr<Importer>) runs the format's destructor too.
    virtual ~Importer() = default;

    // Not virtual: no format can change the order of the steps or skip
    // the checks. Records that cannot be imported are reported, not
    // thrown, and the rest of the input is still imported.
    ImportReport run(std::string_view text, MemberDirectory& directory) const;

protected:
    // Protected: only derived classes can use these. A CsvImporter can
    // still be built and copied, but code outside the hierarchy cannot
    // copy "just the Importer part" of one (that mistake is called slicing).
    Importer() = default;
    Importer(const Importer&) = default;
    Importer& operator=(const Importer&) = default;

private:
    // Private virtual functions: a derived class may override them, but only
    // Importer's own code (run) may call them, so no step can be run on its
    // own, outside the fixed order.
    // `= 0` means "pure virtual": there is no default, every format must
    // supply its own.
    // Step 1, cutting the text into records. The views returned must point
    // into `text` itself, not into a local string that dies on return.
    virtual std::vector<std::string_view> split_records(std::string_view text) const = 0;
    // Step 3, turning one record into a Member.
    // Throws ParseError if the record cannot be read.
    virtual Member parse_record(std::string_view record) const = 0;

    // A hook: a step with a default that a format may override.
    // Step 2: should the record at this 0-based index be skipped as a
    // header? The default, in importer.cpp, says no.
    virtual bool is_header(std::size_t index, std::string_view record) const;
};
// [/snippet:importer]
