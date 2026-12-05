#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "app.hpp"
#include "config.hpp"

// [snippet:main]
int main(int argc, char* argv[]) {
    // 1. Read the configuration. Nothing has been built yet, so a bad
    //    argument costs nothing to refuse.
    // argv holds argc character strings, and argv[0] is the program's name. The
    // range from argv + 1 up to argv + argc is every argument after it;
    // the vector constructor makes one string_view for each, pointing at
    // the original text (no copies). With no arguments the range is empty.
    const std::vector<std::string_view> args(argv + 1, argv + argc);
    const std::optional<app::Config> config = app::parse_config(args);
    if (!config) {
        std::cerr << "usage: arch_enrollment_composition_root [--notify=stream|none]\n";
        return 2;
    }

    // 2. Build the whole object graph in one statement.
    // *config reads the Config inside the optional; this is safe because
    // the empty case returned above. application is a local object, so
    // main owns the whole graph, and std::cout outlives it.
    app::App application{*config, std::cout};

    // 3. Run. The same script as version 0; with the default
    //    configuration the output must be the same text.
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
    for (const std::string_view line : script) {
        std::cout << "> " << line << '\n';
        const std::string reply = application.run(line);  // may print notifications first
        std::cout << reply << '\n';
    }
}  // application is destroyed here, its members in reverse order
// [/snippet:main]
