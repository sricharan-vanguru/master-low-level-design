#include <iostream>
#include <string_view>

#include "formats.hpp"
#include "member.hpp"

namespace {
constexpr std::string_view csv_text =
    "id,name,email\n"
    "1,Kim Lee,kim@example.com\n"
    "2,Sam Roy,sam.example.com\n"
    "3,,ana@example.com\n"
    "1,Kim Again,kim2@example.com\n"
    "4,Lee Park\n";

constexpr std::string_view key_value_text =
    "id: 5\n"
    "name: Dana Fox\n"
    "email: dana@example.com\n"
    "\n"
    "id: 6\n"
    "name: Eli Moss\n"
    "\n"
    "id: 5\n"
    "name: Dana Twin\n"
    "email: twin@example.com\n";

void print(std::string_view format, const ImportReport& report) {
    std::cout << format << ": " << report.imported << " imported, " << report.rejected.size()
              << " rejected\n";
    for (const Rejection& rejection : report.rejected) {
        std::cout << "  record " << rejection.record << ": " << rejection.reason << '\n';
    }
}
}  // namespace

int main() {
    // [snippet:usage]
    // One directory, filled by two imports in turn. The importers hold no
    // data, so they can be const: run() is a const function.
    MemberDirectory directory;
    const CsvImporter csv;
    const KeyValueImporter key_value;

    // csv_text and key_value_text are defined at the top of main.cpp. print,
    // also defined there, writes the counts and each rejection.
    // The second import sees the members the first one stored, so a
    // key-value member with a CSV member's id would be a duplicate.
    print("csv", csv.run(csv_text, directory));
    print("key-value", key_value.run(key_value_text, directory));

    std::cout << "directory:";
    // Each map entry is an (id, member) pair; `const auto& [id, member]`
    // names its two halves without copying them. A std::map walks in key
    // order, so the members print sorted by id.
    for (const auto& [id, member] : directory.members()) {
        std::cout << ' ' << id << ' ' << member.name << ';';
    }
    std::cout << '\n';
    // [/snippet:usage]
}
