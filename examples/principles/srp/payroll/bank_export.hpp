#pragma once

#include <string>
#include <string_view>

// [snippet:bank-export]
// The bank's import format: "NAME;CENTS". Changes when the bank says so.
namespace bank_export {

// Builds one line of the file, for example line("Ana", 80000) gives
// "Ana;80000". Throws std::invalid_argument if the name contains ';' or a
// line break, which the format cannot hold (a ';' would look like the end
// of the name), or if cents is negative. std::string_view is a read-only
// view of someone else's characters, so passing a name copies nothing.
[[nodiscard]] std::string line(std::string_view employee, int cents);

}  // namespace bank_export
// [/snippet:bank-export]
