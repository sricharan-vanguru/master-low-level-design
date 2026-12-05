#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

#include "importer.hpp"

// [snippet:formats]
// One line per member: id,name,email. The first line may be a header.
// Supplies the two required steps and replaces the is_header hook.
// `final`: nothing may derive from it. `override` asks the compiler to
// check that each function really replaces a virtual one in Importer, so a
// typo in a name or parameter type is an error instead of a new function.
// The overrides stay private, as in Importer: callers use run(), which is
// public in the base class.
class CsvImporter final : public Importer {
private:
    std::vector<std::string_view> split_records(std::string_view text) const override;
    bool is_header(std::size_t index, std::string_view record) const override;
    Member parse_record(std::string_view record) const override;
};

// One block per member, blocks separated by a blank line:
//   id: 5
//   name: Dana Fox
//   email: dana@example.com
// Supplies only the two required steps; it keeps the default is_header,
// which never skips a record.
class KeyValueImporter final : public Importer {
private:
    std::vector<std::string_view> split_records(std::string_view text) const override;
    Member parse_record(std::string_view record) const override;
};
// [/snippet:formats]
