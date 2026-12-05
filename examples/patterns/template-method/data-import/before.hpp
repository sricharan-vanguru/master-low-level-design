#pragma once

#include <string_view>

#include "member.hpp"

// Before: one function per format. Each one repeats the whole import.
namespace before {

ImportReport import_csv(std::string_view text, MemberDirectory& directory);
ImportReport import_key_value(std::string_view text, MemberDirectory& directory);

}  // namespace before
