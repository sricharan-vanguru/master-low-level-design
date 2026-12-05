#include "promotion.hpp"

#include <stdexcept>
#include <utility>

namespace kiosk {

namespace {

bool within_day(TimeOfDay time) { return time.minutes >= 0 && time.minutes < minutes_per_day; }

}  // namespace

Promotions::Promotions(std::vector<Promotion> promotions) : promotions_(std::move(promotions)) {
    for (const Promotion& promotion : promotions_) {
        if (promotion.name.empty()) throw std::invalid_argument("a promotion needs a name");
        if (promotion.percent < 1 || promotion.percent > 100) {
            throw std::invalid_argument(promotion.name + ": percent must be 1 to 100");
        }
        if (!within_day(promotion.starts) || !within_day(promotion.ends)) {
            throw std::invalid_argument(promotion.name + ": time outside the day");
        }
        // This also refuses a window that crosses midnight (22:00 to 02:00).
        if (promotion.ends <= promotion.starts) {
            throw std::invalid_argument(promotion.name + ": must end after it starts");
        }
    }
}

// [snippet:best-for]
const Promotion* Promotions::best_for(Size size, TimeOfDay time) const {
    const Promotion* best = nullptr;
    for (const Promotion& promotion : promotions_) {
        // Half-open window: the start minute counts, the end minute does not.
        const bool running = promotion.starts <= time && time < promotion.ends;
        if (!running || promotion.size != size) continue;
        // Strictly greater, so on a tie the one found first is kept.
        if (best == nullptr || promotion.percent > best->percent) best = &promotion;
    }
    return best;
}
// [/snippet:best-for]

// [snippet:quote-impl]
Quote quote(const Order& order, const Promotions& promotions, TimeOfDay time) {
    Quote result;
    for (const OrderLine& line : order.lines()) {
        QuotedLine quoted{line, std::nullopt, Money{}, line.line_total};
        if (const Promotion* promotion = promotions.best_for(line.request.size, time)) {
            quoted.promotion = promotion->name;
            quoted.discount = percent_off(line.line_total, promotion->percent);
            quoted.total = line.line_total - quoted.discount;
        }
        result.subtotal += line.line_total;
        result.discount += quoted.discount;
        result.lines.push_back(std::move(quoted));
    }
    // Each line's total is its subtotal minus its discount, so this also
    // equals the line totals added up: nothing is rounded a second time.
    result.total = result.subtotal - result.discount;
    return result;
}
// [/snippet:quote-impl]

}  // namespace kiosk
