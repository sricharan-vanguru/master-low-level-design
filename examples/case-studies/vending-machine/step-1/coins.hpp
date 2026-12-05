#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace vending {

// [snippet:coin]
// The coins the machine accepts, smallest first (FR-2). The names say the
// value in cents: c10 is 0.10, c200 is 2.00. `enum class` keeps the names
// inside the type (Coin::c10) and stops a Coin from being used as an int by
// accident. The order matters: each enumerator's underlying number (c10 is
// 0, c20 is 1, ... c200 is 4) is used below as an index into an array.
enum class Coin { c10, c20, c50, c100, c200 };

// Every coin, smallest first, so code can loop over all five kinds with
// `for (const Coin coin : all_coins)`. `inline constexpr` makes it one
// constant, fixed at compile time and shared by every file that includes
// this header.
inline constexpr std::array<Coin, 5> all_coins{Coin::c10, Coin::c20, Coin::c50, Coin::c100,
                                               Coin::c200};

// The value of one coin in whole cents. Money is kept in integer cents
// (std::int64_t, a 64-bit integer), never in a double, so 0.10 + 0.20 is
// exactly 30 and never 0.30000000000000004. constexpr allows the answer to
// be worked out at compile time when the coin is known.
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
    // Every Coin returned above. This line exists because the compiler
    // cannot be sure a Coin holds one of the five names (a cast could put
    // any number in it), and a function must not run off its end.
    return 0;  // not reached for a valid Coin
}
// [/snippet:coin]

// [snippet:coins]
// A handful of coins: how many of each kind. A value type, so the
// customer's coins, the change, and the coin box are all the same type.
// It is five counts and nothing else: copying a Coins copies the counts,
// and two Coins are equal when every count is equal. A count never goes
// below zero: add refuses a negative number and remove refuses to take
// coins that are not there.
class Coins {
public:
    // `= default`: a new Coins is empty, every count 0 (see counts_ below).
    Coins() = default;

    // Adds n coins of one kind; `int n = 1` means add(coin) adds one coin.
    // Throws std::invalid_argument if n is negative.
    void add(Coin coin, int n = 1);
    // Adds every coin in other, kind by kind: pour one handful into another.
    void add(const Coins& other);
    // Takes every coin in other out of these coins. It checks first, so a
    // refused remove changes nothing.
    // Throws std::logic_error if these coins do not contain other.
    void remove(const Coins& other);

    int count(Coin coin) const { return counts_[index(coin)]; }
    // The value of all the coins together, in cents.
    std::int64_t total_cents() const;
    bool empty() const { return total_cents() == 0; }
    // True if, for every kind, there are at least as many here as in
    // other: "could other be taken out of these coins?"
    bool contains(const Coins& other) const;

    // `= default` asks the compiler to write ==: two Coins are equal when
    // their counts_ arrays are equal. `friend` lets this free function read
    // the private counts_. Tests use it to compare whole handfuls at once.
    friend bool operator==(const Coins&, const Coins&) = default;

private:
    // The position of a coin's count in counts_: its enumerator's number
    // (c10 is 0, ... c200 is 4). static_cast turns the enum into that
    // number on purpose, since an enum class does not convert by itself.
    static std::size_t index(Coin coin) { return static_cast<std::size_t>(coin); }
    // One count per kind of coin. The `{}` starts every count at 0.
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
