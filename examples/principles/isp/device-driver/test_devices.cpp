#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "before.hpp"
#include "clients.hpp"
#include "devices.hpp"
#include "lld_test.hpp"

namespace {
const FirmwareImage image{"2.1", {0x01}};
}  // namespace

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_THROWS(expression, type) fails
// unless the expression throws that type of exception. They come from the
// site's small test header, lld_test.hpp.

// The flaw, pinned: one fat interface, so each client trips over a
// function the probe cannot honour. Both calls compile; both throw.
LLD_TEST(before_a_probe_breaks_both_clients) {
    before::ClimateBoard board{"lab-1", 21.5, 40.0};
    before::TempProbe probe{"probe-7", 19.0};
    LLD_CHECK_THROWS(before::dashboard_lines({&board, &probe}), std::logic_error);
    LLD_CHECK_THROWS(before::roll_out({&board, &probe}, image), std::logic_error);
}

// A test double for the temperature panel needs two functions, not five.
// It returns fixed values, so the test knows exactly what line to expect.
// namespace { ... } with no name keeps the class private to this file.
namespace {
class FakeThermometer final : public Thermometer {
public:
    std::string id() const override { return "fake"; }
    double read_celsius() const override { return -4.0; }
};
}  // namespace

// The panel formats the fake's id and reading with one decimal place.
LLD_TEST(the_temperature_panel_needs_only_a_thermometer) {
    const FakeThermometer fake;
    const std::vector<std::string> lines = temperature_lines({&fake});
    LLD_CHECK(lines.size() == 1);
    LLD_CHECK(lines[0] == "fake -4.0 C");
}

// Roles are checked at compile time: a probe is only a thermometer.
// static_assert(condition) stops the build if the condition is false.
// std::is_convertible_v<From, To> is true when a From converts implicitly
// to a To; for pointers, that means "is a From one of the To kind?". The
// last line checks that the copy constructor is really deleted.
static_assert(std::is_convertible_v<TempProbe*, Thermometer*>);
static_assert(!std::is_convertible_v<TempProbe*, Updatable*>);
static_assert(!std::is_convertible_v<TempProbe*, Hygrometer*>);
static_assert(std::is_convertible_v<ClimateBoard*, Updatable*>);
static_assert(!std::is_copy_constructible_v<ClimateBoard>);

// One object, seen through three role references. All three reach the
// same board: the same id, and an update through Updatable& changes the
// board itself. The second roll_out finds version 2.1 already there.
LLD_TEST(one_board_plays_every_role) {
    ClimateBoard board{"lab-1", 21.5, 40.0};
    const Thermometer& thermometer = board;
    const Hygrometer& hygrometer = board;
    Updatable& updatable = board;
    LLD_CHECK(thermometer.id() == "lab-1" && hygrometer.id() == "lab-1");
    LLD_CHECK(roll_out({&updatable}, image) == 1);
    LLD_CHECK(board.firmware_version() == "2.1");
    LLD_CHECK(roll_out({&updatable}, image) == 0);  // already up to date
}

// An image with no bytes: install_firmware throws before the version is
// recorded, so the board stays on 2.0 and roll_out never counts it.
// A probe with an empty id is refused by its constructor.
LLD_TEST(an_empty_image_is_refused) {
    ClimateBoard board{"lab-1", 21.5, 40.0};
    LLD_CHECK_THROWS(roll_out({&board}, FirmwareImage{"2.2", {}}), std::invalid_argument);
    LLD_CHECK(board.firmware_version() == "2.0");
    LLD_CHECK_THROWS(TempProbe("", 0.0), std::invalid_argument);
}
// [/snippet:tests]
