#pragma once

#include <string>

// Plain records shared by both designs.
enum class Category { book, cafe };
enum class Customer { regular, member, student, staff };

struct Item {
    std::string name;
    int price_cents = 0;
    Category category = Category::book;
};

// 1799 -> "17.99". Assumes cents >= 0.
inline std::string euros(int cents) {
    return std::to_string(cents / 100) + (cents % 100 < 10 ? ".0" : ".") + std::to_string(cents % 100);
}
