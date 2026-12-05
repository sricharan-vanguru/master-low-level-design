#pragma once

#include <string>
#include <vector>

struct Line {
    std::string item;
    int unit_cents = 0;
    int quantity = 0;
};

using Cart = std::vector<Line>;

// 3473 -> "34.73"
std::string money(int cents);
