#pragma once

#include <string_view>
#include <vector>

#include "line.hpp"

namespace before {

// [snippet:before]
// FLAWED for a growing list of regions. Every region is a value of one
// enum, so adding a region edits this type, and every file that includes
// this header sees the change and is recompiled.
enum class Region { north, south };

// "north" or "south", for printing. One more `switch` on Region that a
// new region must also edit.
std::string_view region_name(Region region);

// Every region's rules, in one function: the total tax, in cents, on all
// lines of `basket` for `region`. Throws std::invalid_argument (from
// amount_cents) for a bad line.
long long tax_cents(const std::vector<Line>& basket, Region region);
// [/snippet:before]

}  // namespace before
