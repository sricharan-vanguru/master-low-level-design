#include <stdexcept>
#include <string>

#include "before.hpp"
#include "devices.hpp"
#include "lld_test.hpp"
#include "theater.hpp"

namespace {
// A fresh set of devices for each test.
struct Room {
    Lights lights;
    Screen screen;
    Projector projector;
    Amplifier amplifier;
    Player player{{"Night Train", "The Long Field"}};

    std::string status() const { return ::status(lights, screen, projector, amplifier, player); }
};

const std::string at_rest =
    "lights 100%, screen up, projector off, amplifier off, player off";
}  // namespace

// [snippet:before-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_THROWS(expression, type) fails
// unless the expression throws that type of exception. They come from the
// site's small test header, lld_test.hpp. Room is a helper struct in this
// file holding a fresh set of the five devices (the player has the titles
// "Night Train" and "The Long Field"), so every test starts from a room at rest.

// Runs the voice assistant's version with a title the player has, and
// proves the amplifier is left on its tv input: the film has no sound.
LLD_TEST(before_one_client_forgot_the_amplifier_input) {
    Room room;
    before::voice_watch("Night Train", room.lights, room.screen, room.projector, room.amplifier,
                        room.player);
    LLD_CHECK(room.amplifier.input() == Source::tv);  // no sound
}

// Runs the voice version with a title the player does not have. It must
// throw, and the check after it proves the player was switched on before
// the throw: the room is left half started (FR-4 fails).
LLD_TEST(before_an_unknown_title_leaves_the_room_half_started) {
    Room room;
    LLD_CHECK_THROWS(before::voice_watch("Unknown Film", room.lights, room.screen,
                                         room.projector, room.amplifier, room.player),
                     std::invalid_argument);
    LLD_CHECK(room.player.is_on());
}
// [/snippet:before-tests]

// [snippet:tests]
// LLD_CHECK_EQ(actual, expected) fails, and prints both values, unless they
// are equal. room.status() is the same one-line description of the five
// devices that the example prints, and at_rest is that line for a room
// where nothing has been touched:
// "lights 100%, screen up, projector off, amplifier off, player off".
// Each test makes its own Room and its own HomeTheater, so no test sees
// another test's changes.

// After watch, every device is in its film state, checked all at once by
// comparing the whole status line. The two string literals next to each
// other are joined by the compiler into one string.
LLD_TEST(watch_sets_up_every_device) {
    Room room;
    HomeTheater theater{room.lights, room.screen, room.projector, room.amplifier, room.player, {}};
    theater.watch("Night Train");
    LLD_CHECK_EQ(room.status(), std::string{"lights 10%, screen down, projector on player, "
                                            "amplifier on player volume 35, playing Night Train"});
}

// finish after a film gives exactly the at-rest line, and a second finish
// on a room already at rest changes nothing and does not throw.
LLD_TEST(finish_returns_every_device_to_rest) {
    Room room;
    HomeTheater theater{room.lights, room.screen, room.projector, room.amplifier, room.player, {}};
    theater.watch("Night Train");
    theater.finish();
    LLD_CHECK_EQ(room.status(), at_rest);
    theater.finish();  // finishing twice is harmless
    LLD_CHECK_EQ(room.status(), at_rest);
}

// FR-4: watch with a title the player lacks throws, and the whole room is
// still at rest. Any device changed before the check would show up as a
// difference in the status line.
LLD_TEST(an_unknown_title_changes_nothing) {
    Room room;
    HomeTheater theater{room.lights, room.screen, room.projector, room.amplifier, room.player, {}};
    LLD_CHECK_THROWS(theater.watch("Unknown Film"), std::invalid_argument);
    LLD_CHECK_EQ(room.status(), at_rest);
}

// Settings{30, 60} sets light_level to 30 and volume to 60, in the order
// the members are declared. watch must use these values, not the defaults.
LLD_TEST(the_settings_choose_the_light_level_and_volume) {
    Room room;
    HomeTheater theater{room.lights, room.screen,
                        room.projector, room.amplifier,
                        room.player, HomeTheater::Settings{30, 60}};
    theater.watch("The Long Field");
    LLD_CHECK_EQ(room.lights.level(), 30);
    LLD_CHECK_EQ(room.amplifier.volume(), 60);
}

// A volume of 150 is refused when the facade is made, not later in watch.
// HomeTheater(...) here creates a temporary facade inside the check, only
// to see whether its constructor throws.
LLD_TEST(settings_out_of_range_are_refused_at_construction) {
    Room room;
    const HomeTheater::Settings too_loud{10, 150};
    LLD_CHECK_THROWS(HomeTheater(room.lights, room.screen, room.projector, room.amplifier,
                                 room.player, too_loud),
                     std::out_of_range);
}

// FR-3: the facade does not hide the devices. While the film plays, the
// test changes the volume and lights directly; the new volume sticks and
// the film keeps playing.
LLD_TEST(the_devices_stay_usable_directly) {
    Room room;
    HomeTheater theater{room.lights, room.screen, room.projector, room.amplifier, room.player, {}};
    theater.watch("Night Train");
    room.amplifier.set_volume(50);
    room.lights.set_level(0);
    LLD_CHECK_EQ(room.amplifier.volume(), 50);
    LLD_CHECK_EQ(room.player.playing(), std::string{"Night Train"});
}

// A second watch while a film plays is not refused: switching the devices
// on again is harmless, and play replaces the title.
LLD_TEST(watching_again_switches_the_title) {
    Room room;
    HomeTheater theater{room.lights, room.screen, room.projector, room.amplifier, room.player, {}};
    theater.watch("Night Train");
    theater.watch("The Long Field");
    LLD_CHECK_EQ(room.player.playing(), std::string{"The Long Field"});
}

// The rules the facade relies on are enforced by the devices themselves,
// with no facade involved. std::out_of_range is itself a kind of
// std::logic_error; the volume check is written with the narrower type,
// so it proves the amplifier objected to the value 101, not to being off.
LLD_TEST(the_devices_reject_commands_in_the_wrong_order) {
    Amplifier amplifier;
    LLD_CHECK_THROWS(amplifier.set_volume(10), std::logic_error);
    amplifier.power_on();
    LLD_CHECK_THROWS(amplifier.set_volume(101), std::out_of_range);
    Projector projector;
    LLD_CHECK_THROWS(projector.set_input(Source::player), std::logic_error);
}
// [/snippet:tests]
