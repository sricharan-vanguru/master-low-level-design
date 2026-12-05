// CPP-11 example: the data both report designs work on.
//
// Ownership: plain value type. Thread safety: safe to share read-only.
#pragma once

#include <string>

namespace lld::composition {

// One loan as the reports see it: a book's title and how late it is. A plain
// struct, because any title and any number of days is acceptable: there is
// no rule to protect, so the members are simply public.
struct Loan {
    std::string title;
    int days_overdue = 0;  // 0 if not overdue
};

}  // namespace lld::composition
