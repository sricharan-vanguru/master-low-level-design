// CS-12 step 1 demo: two cars in a ten-floor building. Car A picks up a
// hall call on its way up, finishes its trip up before it turns round for
// a stop behind it, and car B, nearer, takes a call the other way.

#include <iostream>
#include <string>

#include "building.hpp"

using namespace lift;

namespace {

void say(const std::string& request, const Answer& answer) {
    std::cout << "  " << request << ": " << answer.text << "\n";
}

}  // namespace

// [snippet:demo]
int main() {
    // Floors 0 to 9, doors open for 2 ticks, A starts at 0 and B at 9.
    Building building(BuildingConfig{10, 2, {0, 9}, nearest_car});
    std::cout << building.describe() << "\n";
    say("hall call 12 up", building.hall_call(12, Direction::up));
    say("hall call 9 up", building.hall_call(9, Direction::up));
    say("in car A, press 7", building.car_call(0, 7));
    say("hall call 4 up", building.hall_call(4, Direction::up));  // on A's way up
    say("hall call 8 down", building.hall_call(8, Direction::down));  // B is one floor away

    // Run until nothing is left to do (with a limit, in case of a bug).
    while (!building.settled() && building.now() < 40) {
        building.tick();
        std::cout << building.describe() << "\n";
        if (building.now() == 5) {
            // The person who got in at 4 wants floor 2: behind A, so A
            // goes on up to 7 first and serves 2 on the way back down.
            say("in car A, press 2", building.car_call(0, 2));
        }
    }
}
// [/snippet:demo]
