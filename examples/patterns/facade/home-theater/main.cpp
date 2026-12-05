#include <iostream>
#include <stdexcept>

#include "before.hpp"
#include "devices.hpp"
#include "theater.hpp"

int main() {
    {
        // [snippet:before-usage]
        // A fresh room: every device in its starting state. The player is
        // given a library of two titles, written as a brace list that
        // becomes its std::set. Then the voice assistant's version runs,
        // and status() prints one line describing all five devices.
        Lights lights;
        Screen screen;
        Projector projector;
        Amplifier amplifier;
        Player player{{"Night Train", "The Long Field"}};
        before::voice_watch("Night Train", lights, screen, projector, amplifier, player);
        std::cout << "before: " << status(lights, screen, projector, amplifier, player) << "\n";
        // [/snippet:before-usage]
    }

    // [snippet:usage]
    // main owns the devices: they are local variables, created before the
    // facade. Local variables are destroyed in reverse order, so the
    // facade goes first and its pointers never outlive the devices.
    Lights lights;
    Screen screen;
    Projector projector;
    Amplifier amplifier;
    Player player{{"Night Train", "The Long Field"}};
    // The last argument, {}, is a default Settings: light level 10, volume 35.
    HomeTheater theater{lights, screen, projector, amplifier, player, {}};

    theater.watch("Night Train");
    std::cout << "watch:  " << status(lights, screen, projector, amplifier, player) << "\n";

    amplifier.set_volume(50);  // finer control: use the device directly
    std::cout << "louder: " << status(lights, screen, projector, amplifier, player) << "\n";

    theater.finish();
    std::cout << "finish: " << status(lights, screen, projector, amplifier, player) << "\n";

    // The room is at rest again. watch checks the title before touching any
    // device, so it throws std::invalid_argument and the catch block prints
    // the message; the "after" line then shows that nothing changed.
    try {
        theater.watch("Unknown Film");
    } catch (const std::invalid_argument& error) {
        std::cout << "refused: " << error.what() << "\n";
    }
    std::cout << "after:  " << status(lights, screen, projector, amplifier, player) << "\n";
    // [/snippet:usage]
}
