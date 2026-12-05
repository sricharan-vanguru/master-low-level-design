#pragma once

#include <string>

// Plain records shared by both designs.
struct Item {
    std::string name;
    int price_cents = 0;
    int weight_grams = 0;
    int quantity = 1;
};

// What a shipping rate needs to know about an order, and nothing more.
struct Parcel {
    int weight_grams = 0;
    int goods_cents = 0;
    bool abroad = false;
};

// Whole or part kilograms above a limit: 2001 g is 1 kg above 2000 g.
constexpr int started_kg_above(int weight_grams, int limit_grams) {
    return weight_grams <= limit_grams ? 0 : (weight_grams - limit_grams + 999) / 1000;
}
