#include "split.hpp"

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <stdexcept>

namespace money {

// [snippet:impl]
// The whole algorithm, in three stages: (1) refuse bad input before doing
// anything, (2) give every part its exact share rounded down, noting how
// much each one lost, (3) hand the few cents still missing to the parts
// that lost the most. `weights` is passed by const reference: read, never
// copied or changed. The result is a new vector, one part per weight.
std::vector<Cents> split(Cents total, const std::vector<int>& weights) {
    // Stage 1: every check comes first, so a refused call works nothing out.
    if (weights.empty()) throw std::invalid_argument("split: no weights");
    if (total < 0) throw std::invalid_argument("split: negative total");
    if (total > max_total) throw std::out_of_range("split: total too large");
    // Add up the weights, checking each one on the way. weight_sum is a
    // Cents (64 bits) so that the sum of many large weights cannot overflow.
    Cents weight_sum = 0;
    for (const int w : weights) {
        if (w < 0) throw std::invalid_argument("split: negative weight");
        if (w > max_weight) throw std::out_of_range("split: weight too large");
        weight_sum += w;
    }
    // Checked last, because it needs the sum; it also rules out dividing
    // by zero below.
    if (weight_sum == 0) throw std::invalid_argument("split: every weight is zero");

    // Stage 2. Each exact share is `total * w / weight_sum`. Round it down, and
    // remember what was rounded away.
    // parts[i] and rounded_away[i] belong to weights[i]; both vectors start
    // with one zero per weight.
    std::vector<Cents> parts(weights.size());
    std::vector<Cents> rounded_away(weights.size());
    Cents given = 0;  // how many cents the rounded-down parts hand out
    for (std::size_t i = 0; i < weights.size(); ++i) {
        // Multiply before dividing, in whole numbers: dividing first would
        // throw away the fraction before it could be counted. The limits in
        // split.hpp keep this product inside 64 bits.
        const Cents exact_times_sum = total * weights[i];
        // Integer division rounds down here (neither number is negative)...
        parts[i] = exact_times_sum / weight_sum;
        // ...and % is the remainder it dropped. The cents rounded away are
        // rounded_away[i] / weight_sum; comparing the remainders alone is
        // enough, because every part shares the same weight_sum.
        rounded_away[i] = exact_times_sum % weight_sum;
        given += parts[i];
    }

    // Stage 3. Fewer cents are left than there are parts. Hand them out, one
    // each, largest rounding first; stable_sort keeps ties in order.
    // (Why fewer: each part lost less than one cent, so together they lost
    // less than one cent per part, and what they lost is a whole number.)
    // `order` starts as the indexes 0, 1, 2, ...; std::iota fills a range
    // with a value and the numbers after it.
    std::vector<std::size_t> order(weights.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    // Sort the indexes, not the parts, so each part keeps its place in the
    // answer. The lambda says "a goes before b if a lost more"; it captures
    // rounded_away by reference ([&]) to read it. std::stable_sort, unlike
    // std::sort, never reorders two equal elements, so among equal
    // remainders the earlier index stays first: the tie rule.
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        return rounded_away[a] > rounded_away[b];
    });
    // `left` counts the cents still to give and `k` walks along `order`.
    // Each step gives one cent to the next index in the sorted order. `k` is
    // a Cents to match `left`, so it is cast to std::size_t to index.
    for (Cents left = total - given, k = 0; left > 0; --left, ++k) {
        ++parts[order[static_cast<std::size_t>(k)]];
    }
    return parts;
}
// [/snippet:impl]

std::vector<Cents> split_equally(Cents total, int people) {
    if (people < 1) throw std::invalid_argument("split_equally: nobody to split between");
    return split(total, std::vector<int>(static_cast<std::size_t>(people), 1));
}

}  // namespace money
