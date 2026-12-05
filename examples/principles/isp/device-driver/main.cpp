#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "before.hpp"
#include "clients.hpp"
#include "devices.hpp"
#include "firmware.hpp"

int main() {
    const FirmwareImage image{"2.1", {0x7f, 0x45, 0x4c, 0x46}};

    std::cout << "before:\n";
    before::ClimateBoard board_before{"lab-1", 21.5, 40.0};
    before::TempProbe probe_before{"probe-7", 19.0};
    try {
        for (const std::string& line : before::dashboard_lines({&board_before, &probe_before})) {
            std::cout << "  " << line << '\n';
        }
    } catch (const std::logic_error& error) {
        std::cout << "  dashboard failed: " << error.what() << '\n';
    }
    try {
        before::roll_out({&board_before, &probe_before}, image);
    } catch (const std::logic_error& error) {
        std::cout << "  roll-out failed: " << error.what() << '\n';
    }

    std::cout << "after:\n";
    // [snippet:usage]
    // main owns both devices. The clients get plain pointers to them (&board
    // is the address of board) and keep nothing after the call.
    ClimateBoard board{"lab-1", 21.5, 40.0};
    TempProbe probe{"probe-7", 19.0};

    // Each client gets only the devices that can play its role.
    // `{&board, &probe}` builds the std::vector<const Thermometer*> that
    // temperature_lines takes; each pointer is converted to point at the
    // device's Thermometer part.
    for (const std::string& line : temperature_lines({&board, &probe})) {
        std::cout << "  " << line << '\n';
    }
    // Only the board has a humidity sensor, so only the board is passed.
    for (const std::string& line : humidity_lines({&board})) {
        std::cout << "  " << line << '\n';
    }
    const int updated = roll_out({&board}, image);  // roll_out({&probe}, ...) does not compile
    std::cout << "  updated " << updated << " device(s) to " << board.firmware_version() << '\n';
    // [/snippet:usage]
}
