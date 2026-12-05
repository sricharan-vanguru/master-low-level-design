#pragma once

#include <string>

#include "invoice.hpp"

// [snippet:format]
// Output formats depend on Invoice; Invoice does not depend on them.
// A free function, not a member: it reads the invoice only through its
// public functions, so a new layout (HTML, PDF) is a new function here, and
// Invoice itself does not change. The invoice is taken by const reference:
// read in place, never copied or changed.
[[nodiscard]] std::string render_text(const Invoice& invoice);
// [/snippet:format]
