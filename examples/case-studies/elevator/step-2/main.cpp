// CS-12 step 2 demo: car A is an express (floors 0 and 6 to 9), B and C
// stop everywhere. A hall call that A would win goes to B because A skips
// that floor; B is then taken out of service and its call goes to C; then
// C is taken out too, so a call waits until B is back.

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
    BuildingConfig config;
    config.floors = 10;
    config.door_ticks = 2;
    config.car_starts = {0, 4, 9};
    config.express = {{0, {0, 6, 7, 8, 9}}};  // car 0 (A) is the express
    config.maintenance_floor = 0;
    Building building(config);

    std::cout << building.describe() << "\n";
    say("in car A, press 3", building.car_call(0, 3));
    say("in car A, press 8", building.car_call(0, 8));
    say("hall call 1 up", building.hall_call(1, Direction::up));  // A is nearest but skips 1

    while (!building.settled() && building.now() < 40) {
        building.tick();
        std::cout << building.describe() << "\n";
        switch (building.now()) {
        case 2:
            say("take B out of service", building.take_out_of_service(1));
            break;
        case 5:
            say("take C out of service", building.take_out_of_service(2));
            say("hall call 3 down", building.hall_call(3, Direction::down));
            say("in car C, press 2", building.car_call(2, 2));
            break;
        case 8:
            say("return C to service", building.return_to_service(2));  // still on its way
            break;
        case 12:
            say("return B to service", building.return_to_service(1));
            break;
        default:
            break;
        }
    }
}
// [/snippet:demo]
