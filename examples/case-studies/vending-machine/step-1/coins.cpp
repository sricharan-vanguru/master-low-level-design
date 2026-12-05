#include "coins.hpp"

#include <algorithm>
#include <stdexcept>

namespace vending {

void Coins::add(Coin coin, int n) {
    if (n < 0) throw std::invalid_argument("cannot add a negative number of coins");
    counts_[index(coin)] += n;
}

void Coins::add(const Coins& other) {
    for (const Coin coin : all_coins) counts_[index(coin)] += other.count(coin);
}

void Coins::remove(const Coins& other) {
    if (!contains(other)) throw std::logic_error("removing coins that are not there");
    for (const Coin coin : all_coins) counts_[index(coin)] -= other.count(coin);
}

std::int64_t Coins::total_cents() const {
    std::int64_t total = 0;
    for (const Coin coin : all_coins) total += count(coin) * value_cents(coin);
    return total;
}

bool Coins::contains(const Coins& other) const {
    return std::ranges::all_of(all_coins,
                               [&](Coin coin) { return count(coin) >= other.count(coin); });
}

// [snippet:make-change]
// namespace { ... } with no name keeps search private to this file: only
// make_change, below, can call it.
namespace {

// Tries coins from all_coins[index] down to the smallest, taking as many
// of the larger coin as possible first and backing off one at a time.
// `below[i]` is the value of every available coin smaller than
// all_coins[i]; a branch that cannot reach `remaining` stops at once.
//
// In:  remaining, the cents still to pay; index, the position in all_coins
//      of the largest coin still allowed (4 is 2.00, 0 is 0.10, -1 means
//      none left); available, the coins that may be used; below, the
//      table described above; chosen, the coins picked so far.
// Out: true if remaining can be paid exactly, and then chosen has been
//      updated to include the coins that pay it; false if it cannot, and
//      then chosen is untouched (every try works on a copy).
// Each level of the recursion decides one kind of coin, largest first, so
// it is at most six calls deep: one per kind, plus one that finds
// remaining == 0 or has no kinds left.
bool search(std::int64_t remaining, int index, const Coins& available,
            const std::array<std::int64_t, all_coins.size() + 1>& below, Coins& chosen) {
    if (remaining == 0) return true;  // paid exactly: nothing more to add
    if (index < 0) return false;      // money still owed, but no kinds of coin left
    // The index as the unsigned type that std::array indexing expects.
    const auto i = static_cast<std::size_t>(index);
    // The early stop: below[i] plus all the coins of this kind is every
    // coin still allowed. If even all of them together are worth less than
    // remaining, no choice from here can work, so do not try any.
    if (remaining > below[i] + available.count(all_coins[i]) * value_cents(all_coins[i])) {
        return false;
    }
    const Coin coin = all_coins[i];
    // The most coins of this kind worth trying: no more than there are,
    // and no more than fit in remaining (integer division rounds down).
    // The <std::int64_t> picks the type, because count is an int and the
    // division gives an int64_t, and std::min needs both the same.
    const std::int64_t most = std::min<std::int64_t>(available.count(coin),
                                                     remaining / value_cents(coin));
    // Back off one coin at a time: try `most` of this coin, then one fewer,
    // down to none. For each, ask the smaller coins to pay the rest.
    for (std::int64_t n = most; n >= 0; --n) {
        // A copy, so a failed try leaves chosen exactly as it was.
        Coins attempt = chosen;
        attempt.add(coin, static_cast<int>(n));  // n <= a count, so it fits in an int
        if (search(remaining - n * value_cents(coin), index - 1, available, below, attempt)) {
            // The smaller coins paid the rest (and added themselves to
            // attempt), so attempt is a full answer: keep it and stop.
            chosen = attempt;
            return true;
        }
    }
    return false;  // no number of this coin, 0 included, led to an answer
}

}  // namespace

// The entry point. Returns the change for amount_cents taken from
// available, or std::nullopt ("no value") if no combination of those coins
// adds up to it exactly. available is only read, never changed: the caller
// takes the change out of its coins itself, once it has decided to sell.
// Throws std::invalid_argument for a negative amount. Zero is fine, and
// gives an empty Coins.
std::optional<Coins> make_change(std::int64_t amount_cents, const Coins& available) {
    if (amount_cents < 0) throw std::invalid_argument("change cannot be negative");
    // Build the table for the early stop. below[0] is 0 (nothing is
    // smaller than 0.10), and each next entry adds the value of all the
    // available coins of one more kind, so below[5] is the value of
    // everything. The `{}` starts every entry at 0.
    std::array<std::int64_t, all_coins.size() + 1> below{};
    for (std::size_t i = 1; i <= all_coins.size(); ++i) {
        below[i] = below[i - 1] + available.count(all_coins[i - 1]) * value_cents(all_coins[i - 1]);
    }
    Coins chosen;  // starts empty; search fills it in only on success
    // Start from the largest coin, 2.00, at the last position, 4.
    const int largest = static_cast<int>(all_coins.size()) - 1;
    if (!search(amount_cents, largest, available, below, chosen)) return std::nullopt;
    return chosen;  // wrapped into a std::optional that holds a value
}
// [/snippet:make-change]

std::string format_cents(std::int64_t cents) {
    const std::int64_t rest = cents % 100;
    return std::to_string(cents / 100) + (rest < 10 ? ".0" : ".") + std::to_string(rest);
}

std::string describe(const Coins& coins) {
    std::string text;
    for (auto it = all_coins.rbegin(); it != all_coins.rend(); ++it) {
        if (coins.count(*it) == 0) continue;
        if (!text.empty()) text += " + ";
        text += std::to_string(coins.count(*it)) + " x " + format_cents(value_cents(*it));
    }
    return text.empty() ? "none" : text;
}

}  // namespace vending
