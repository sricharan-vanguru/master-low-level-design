#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace vending {

// [snippet:coin]
// The coins the machine accepts, smallest first (FR-2).
enum class Coin { c10, c20, c50, c100, c200 };

inline constexpr std::array<Coin, 5> all_coins{Coin::c10, Coin::c20, Coin::c50, Coin::c100,
                                               Coin::c200};

constexpr std::int64_t value_cents(Coin coin) {
    switch (coin) {
        case Coin::c10:
            return 10;
        case Coin::c20:
            return 20;
        case Coin::c50:
            return 50;
        case Coin::c100:
            return 100;
        case Coin::c200:
            return 200;
    }
    return 0;  // not reached for a valid Coin
}
// [/snippet:coin]

// [snippet:coins]
// A handful of coins: how many of each kind. A value type, so the
// customer's coins, the change, and the coin box are all the same type.
class Coins {
public:
    Coins() = default;

    // Throws std::invalid_argument if n is negative.
    void add(Coin coin, int n = 1);
    void add(const Coins& other);
    // Throws std::logic_error if these coins do not contain other.
    void remove(const Coins& other);

    int count(Coin coin) const { return counts_[index(coin)]; }
    std::int64_t total_cents() const;
    bool empty() const { return total_cents() == 0; }
    bool contains(const Coins& other) const;

    friend bool operator==(const Coins&, const Coins&) = default;

private:
    static std::size_t index(Coin coin) { return static_cast<std::size_t>(coin); }
    std::array<int, all_coins.size()> counts_{};
};
// [/snippet:coins]

// FR-5: coins from `available` that add up to exactly `amount_cents`,
// preferring larger coins; nothing if no combination does.
std::optional<Coins> make_change(std::int64_t amount_cents, const Coins& available);

// For displays and the demo: "1 x 0.50 + 2 x 0.20", or "none".
std::string describe(const Coins& coins);
std::string format_cents(std::int64_t cents);

}  // namespace vending
