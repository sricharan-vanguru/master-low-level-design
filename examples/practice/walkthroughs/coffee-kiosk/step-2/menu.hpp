#pragma once

#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "money.hpp"

namespace kiosk {

// [snippet:menu]
// The sizes and options are closed lists that change only when the shop
// changes its menu boards, so they are enums, not strings: a typo such as
// "lrage" fails to compile instead of failing at the counter.
enum class Size { small, medium, large };
enum class Option { oat_milk, extra_shot, vanilla_syrup, caramel_syrup };

[[nodiscard]] std::string_view to_string(Size size);
[[nodiscard]] std::string_view to_string(Option option);

// One drink on the menu. Plain data: the Menu checks it once, when the
// menu is built, and nothing changes it afterwards.
struct MenuItem {
    std::string id;                // what the screen sends, for example "latte"
    std::string name;              // what the screen shows, for example "Latte"
    std::map<Size, Money> prices;  // the sizes sold; a size not listed is not offered
    std::set<Option> options;      // the options this drink may have
};

// The largest price one size or option may have, 100.00. It is a guard
// against a typo in the menu file (45000 cents instead of 450), not a rule
// the shop asked for.
inline constexpr Money max_price = cents(10'000);

// The drinks the kiosk sells and what each option costs. Option prices are
// shared by every drink (oat milk costs the same in a latte and a tea).
class Menu {
public:
    // Throws std::invalid_argument if there are no items; an item has an
    // empty id or name, a repeated id, no sizes, or a size price that is
    // not between 0.01 and max_price; an allowed option has no price; or an
    // option price is not between 0.00 and max_price (an option may be free).
    Menu(std::vector<MenuItem> items, std::map<Option, Money> option_prices);

    // The item with this id, or nullptr if it is not on the menu. The
    // pointer stays valid as long as this Menu exists and is not assigned
    // a new value: nothing else adds or removes an item.
    [[nodiscard]] const MenuItem* find(std::string_view id) const;

    // The price of an option. Throws std::out_of_range if it has none, which
    // the constructor rules out for every option some item allows.
    [[nodiscard]] Money price_of(Option option) const { return option_prices_.at(option); }

    [[nodiscard]] const std::vector<MenuItem>& items() const { return items_; }

private:
    std::vector<MenuItem> items_;
    std::map<Option, Money> option_prices_;
};
// [/snippet:menu]

}  // namespace kiosk
