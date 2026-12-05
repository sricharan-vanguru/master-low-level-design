// A day at one locker bank, with the real clock, random codes, and a
// file that survives a restart. The codes and times differ on every run,
// so the demo prints only what does not: compartments and refusals.
// Expiry takes 72 hours, so only the tests, which control the clock,
// can show it.

#include "adapters.hpp"
#include "service.hpp"
#include "store.hpp"

#include <filesystem>
#include <iostream>
#include <random>
#include <string>
#include <variant>
#include <vector>

namespace {

using lockers::Size;

void report(const lockers::DropOffResult& result, Size parcel) {
    std::cout << "drop off " << lockers::size_name(parcel) << ": ";
    if (const auto* r = std::get_if<lockers::Reservation>(&result)) {
        std::cout << "compartment " << r->compartment << '\n';
    } else {
        std::cout << lockers::refusal_name(std::get<lockers::Refusal>(result)) << '\n';
    }
}

void report(const lockers::PickUpResult& result, const char* what) {
    std::cout << "pick up with " << what << ": ";
    if (const auto* opened = std::get_if<lockers::Opened>(&result)) {
        std::cout << "compartment " << opened->compartment << " opens\n";
    } else {
        std::cout << lockers::refusal_name(std::get<lockers::Refusal>(result)) << '\n';
    }
}

std::filesystem::path demo_file() {
    std::random_device device;
    return std::filesystem::temp_directory_path() /
           ("lld-lockers-demo-" + std::to_string(device()) + ".txt");
}

}  // namespace

int main() {
    // [snippet:composition]
    // The composition root: the one place that picks the real parts. Four
    // compartments: one small, two medium, one large.
    const std::vector<lockers::Compartment> bank{
        {1, Size::small}, {2, Size::medium}, {3, Size::medium}, {4, Size::large}};
    // A file name in the temporary directory, with a random number in it,
    // so each run starts with no file: an empty locker.
    const std::filesystem::path file = demo_file();
    // The production clock and code source. They are created here, before
    // any store or service, so they outlive every service that refers to
    // them, as DropOffService requires.
    lockers::SystemClock clock;
    lockers::RandomCodes codes;
    // [/snippet:composition]

    std::string first_code;
    {
        lockers::FileStore store(file);
        lockers::DropOffService service(bank, store, clock, codes);
        for (const Size parcel : {Size::small, Size::small, Size::large, Size::medium, Size::small}) {
            const lockers::DropOffResult result = service.drop_off(parcel);
            if (first_code.empty()) first_code = std::get<lockers::Reservation>(result).code;
            report(result, parcel);
        }
    }

    std::cout << "-- the locker restarts\n";
    lockers::FileStore store(file);
    lockers::DropOffService service(bank, store, clock, codes);
    std::cout << "reservations kept: " << store.all().size() << '\n';
    report(service.pick_up(first_code), "the first code");
    report(service.pick_up(first_code), "the first code again");
    report(service.pick_up("NOT-A-CODE"), "a made-up code");
    report(service.drop_off(Size::small), Size::small);

    std::filesystem::remove(file);
}
