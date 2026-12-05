#include <iostream>
#include <string>
#include <string_view>

#include "registrar.hpp"

// [snippet:main]
int main() {
    // The layered version runs the same script and must print the same text.
    // A fixed array of commands, built into the program. Each entry is a
    // std::string_view pointing at a string literal, which lives for the whole
    // run, so nothing is copied or freed. constexpr: it is known at compile time.
    constexpr std::string_view script[] = {
        "course CS101 2 Software Design",
        "student S1 Ada Lovelace",
        "student S2 Grace Hopper",
        "student S3 Alan Turing",
        "student S4 Barbara Liskov",
        "enroll S1 CS101",
        "enroll S2 CS101",
        "enroll S3 CS101",
        "enroll S4 CS101",
        "enroll S3 CS101",
        "enroll S9 CS101",
        "drop S1 CS101",
        "report CS101",
        "drop S4 CS101",
        "enroll S1 CS999",
        "report CS101",
    };

    // The Registrar borrows std::cout for its notifications, so notification
    // lines and replies end up interleaved in one output, in the order they
    // happen. std::cout outlives the Registrar, as the constructor requires.
    Registrar registrar{std::cout};
    // A string_view is small, so each line is taken by value (a cheap copy).
    for (const std::string_view line : script) {
        std::cout << "> " << line << '\n';
        const std::string reply = registrar.run(line);  // may print notifications first
        std::cout << reply << '\n';
    }
}
// [/snippet:main]
