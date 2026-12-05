#include <iostream>
#include <string>
#include <string_view>

#include "commands.hpp"
#include "registry.hpp"

// [snippet:main]
// Runs a fixed script of commands through the application, printing each
// command after "> " and then its reply. Notifications from published events
// go to the same std::cout, so they appear just before the reply of the
// command that caused them.
int main() {
    // A new script: courses are now limited to three per student.
    // A plain array of string_views to string literals: the text lives in
    // the program itself for its whole run, so nothing is allocated.
    constexpr std::string_view script[] = {
        "course CS101 2 Software Design",
        "course MA101 30 Linear Algebra",
        "course PH101 30 Physics",
        "course EN101 30 Technical Writing",
        "course cs-1 10 Bad Code",  // refused: not a well-formed course code
        "student S1",
        "student S2",
        "student S3",
        "enroll S1 CS101",
        "enroll S2 CS101",
        "enroll S3 CS101",  // CS101 has 2 seats, both taken: S3 is waitlisted
        "enroll S3 MA101",
        "enroll S3 PH101",
        "enroll S3 EN101",  // refused: 3 courses, counting the CS101 waitlist place
        "enroll S3 CS101",  // refused: already in CS101 (checked before the limit)
        "load S3",
        "drop S1 CS101",  // frees a seat: S3 is promoted from the waitlist
        "report CS101",
        "drop S3 PH101",
        "enroll S3 EN101",
        "load S3",
        "enroll S9 CS101",  // refused: S9 was never added
    };

    // The registry writes notifications to std::cout, which outlives it.
    app::Registry registry{std::cout};
    for (const std::string_view line : script) {
        std::cout << "> " << line << '\n';
        const std::string reply = app::run_command(registry, line);  // may print notifications first
        std::cout << reply << '\n';
    }
}
// [/snippet:main]
