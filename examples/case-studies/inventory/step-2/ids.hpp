#pragma once

#include <compare>
#include <cstdint>
#include <string>
#include <utility>

namespace inventory {

// [snippet:ids]
// A value with a type of its own. A ProductId and a WarehouseId both hold a
// string, but they are different types, so passing a warehouse where a
// product is expected does not compile. The constructor is explicit, so a
// bare string or number cannot slip in either: you write ProductId{"apple"}.
//
// Tag is an empty struct used only to make each kind of id a distinct type;
// Rep is what the id holds (a std::string or a number).
template <typename Tag, typename Rep>
class StrongId {
public:
    explicit StrongId(Rep value) : value_(std::move(value)) {}

    // On a named id, a reference to the value. On a temporary id (say, the
    // one returned by a function call) a copy, because a reference into the
    // temporary would dangle once the statement ends.
    [[nodiscard]] const Rep& value() const& { return value_; }
    [[nodiscard]] Rep value() && { return std::move(value_); }

    // Compare by the value held. The ordering lets an id be a std::map key.
    friend bool operator==(const StrongId&, const StrongId&) = default;
    friend auto operator<=>(const StrongId&, const StrongId&) = default;

private:
    Rep value_;
};

struct ProductTag {};
struct WarehouseTag {};
struct ReservationTag {};
struct BatchTag {};

using ProductId = StrongId<ProductTag, std::string>;
using WarehouseId = StrongId<WarehouseTag, std::string>;
// Reservation ids are handed out by the inventory, counting up from 1.
using ReservationId = StrongId<ReservationTag, std::uint64_t>;
// Batch ids are handed out by the inventory when stock arrives, counting up
// from 1, so a lower id always means an earlier delivery. A batch keeps its id
// when part of it moves to another warehouse: it is still the same lot.
using BatchId = StrongId<BatchTag, std::uint64_t>;
// [/snippet:ids]

}  // namespace inventory
