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
namespace {

// Tries coins from all_coins[index] down to the smallest, taking as many
// of the larger coin as possible first and backing off one at a time.
// `below[i]` is the value of every available coin smaller than
// all_coins[i]; a branch that cannot reach `remaining` stops at once.
bool search(std::int64_t remaining, int index, const Coins& available,
            const std::array<std::int64_t, all_coins.size() + 1>& below, Coins& chosen) {
    if (remaining == 0) return true;
    if (index < 0) return false;
    const auto i = static_cast<std::size_t>(index);
    if (remaining > below[i] + available.count(all_coins[i]) * value_cents(all_coins[i])) {
        return false;
    }
    const Coin coin = all_coins[i];
    const std::int64_t most = std::min<std::int64_t>(available.count(coin),
                                                     remaining / value_cents(coin));
    for (std::int64_t n = most; n >= 0; --n) {
        Coins attempt = chosen;
        attempt.add(coin, static_cast<int>(n));
        if (search(remaining - n * value_cents(coin), index - 1, available, below, attempt)) {
            chosen = attempt;
            return true;
        }
    }
    return false;
}

}  // namespace

std::optional<Coins> make_change(std::int64_t amount_cents, const Coins& available) {
    if (amount_cents < 0) throw std::invalid_argument("change cannot be negative");
    std::array<std::int64_t, all_coins.size() + 1> below{};
    for (std::size_t i = 1; i <= all_coins.size(); ++i) {
        below[i] = below[i - 1] + available.count(all_coins[i - 1]) * value_cents(all_coins[i - 1]);
    }
    Coins chosen;
    const int largest = static_cast<int>(all_coins.size()) - 1;
    if (!search(amount_cents, largest, available, below, chosen)) return std::nullopt;
    return chosen;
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
