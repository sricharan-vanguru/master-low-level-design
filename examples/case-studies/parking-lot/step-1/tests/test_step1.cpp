// Step 1: compatibility and allocation (AC-1.1 to AC-1.4).
#include "lld_test.hpp"
#include "parking_lot.hpp"

#include <optional>
#include <stdexcept>

using namespace parking;

namespace {
// Spots 1-2 small, 3-4 regular, 5 large.
ParkingLot small_lot() {
    return ParkingLot({SpotSize::small, SpotSize::small, SpotSize::regular,
                       SpotSize::regular, SpotSize::large});
}
}  // namespace

LLD_TEST(fits_matches_the_table_for_all_nine_pairs) {
    LLD_CHECK(fits(VehicleKind::motorcycle, SpotSize::small));
    LLD_CHECK(fits(VehicleKind::motorcycle, SpotSize::regular));
    LLD_CHECK(fits(VehicleKind::motorcycle, SpotSize::large));
    LLD_CHECK(!fits(VehicleKind::car, SpotSize::small));
    LLD_CHECK(fits(VehicleKind::car, SpotSize::regular));
    LLD_CHECK(fits(VehicleKind::car, SpotSize::large));
    LLD_CHECK(!fits(VehicleKind::van, SpotSize::small));
    LLD_CHECK(!fits(VehicleKind::van, SpotSize::regular));
    LLD_CHECK(fits(VehicleKind::van, SpotSize::large));
}

// [snippet:allocation-tests]
// LLD_TEST(name) defines one test, LLD_CHECK(condition) records a failure if
// the condition is false, and LLD_CHECK_EQ(actual, expected) does the same
// for "actual == expected" and prints both values when they differ. They
// come from the site's small test header, lld_test.hpp. small_lot(), a
// helper in this file, builds spots 1-2 small, 3-4 regular, and 5 large.

// AC-1.2: each vehicle gets the smallest size it fits, lowest number first.
// park returns an optional; comparing it with SpotId{3} is true only if it
// holds a spot and that spot is 3.
LLD_TEST(ac_1_2_smallest_fitting_size_then_lowest_number) {
    ParkingLot lot = small_lot();
    // A car skips the small spots, so it gets the first regular one, 3. The
    // motorcycle then gets small spot 1, not a regular one.
    LLD_CHECK(lot.park(VehicleKind::car) == SpotId{3});
    LLD_CHECK(lot.park(VehicleKind::motorcycle) == SpotId{1});
    LLD_CHECK(lot.park(VehicleKind::car) == SpotId{4});
    // Regular spots are full: the next car gets the large spot.
    LLD_CHECK(lot.park(VehicleKind::car) == SpotId{5});
}

// AC-1.3: once the only large spot is taken, a second van is refused, even
// though four smaller spots are free. The last check proves the refusal
// did not quietly take a small spot instead.
LLD_TEST(ac_1_3_no_fitting_spot_means_no_entry_even_if_others_are_free) {
    ParkingLot lot = small_lot();
    LLD_CHECK(lot.park(VehicleKind::van) == SpotId{5});
    LLD_CHECK(lot.park(VehicleKind::van) == std::nullopt);
    LLD_CHECK_EQ(lot.free_spots(SpotSize::small), 2);
}
// [/snippet:allocation-tests]

LLD_TEST(ac_1_4_free_counts_follow_parking_and_leaving) {
    ParkingLot lot = small_lot();
    const std::optional<SpotId> spot = lot.park(VehicleKind::motorcycle);
    LLD_CHECK_EQ(lot.free_spots(SpotSize::small), 1);
    lot.leave(*spot);
    LLD_CHECK_EQ(lot.free_spots(SpotSize::small), 2);
    // A freed spot is handed out again, lowest number first.
    LLD_CHECK(lot.park(VehicleKind::motorcycle) == SpotId{1});
}

LLD_TEST(leaving_a_free_or_unknown_spot_is_an_error) {
    ParkingLot lot = small_lot();
    LLD_CHECK_THROWS(lot.leave(SpotId{1}), std::invalid_argument);
    LLD_CHECK_THROWS(lot.leave(SpotId{0}), std::invalid_argument);
    LLD_CHECK_THROWS(lot.leave(SpotId{6}), std::invalid_argument);
}

LLD_TEST(an_empty_lot_admits_nobody) {
    ParkingLot lot({});
    LLD_CHECK(lot.park(VehicleKind::motorcycle) == std::nullopt);
}
