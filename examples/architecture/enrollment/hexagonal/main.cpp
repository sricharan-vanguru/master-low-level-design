#include <iostream>
#include <string>
#include <string_view>

#include "console.hpp"
#include "enrollment_service.hpp"
#include "memory_courses.hpp"
#include "memory_students.hpp"
#include "stream_notifier.hpp"

// [snippet:main]
int main() {
    // The same script as version 0; the output must be the same text.
    // An array of std::string_view, each a view of a string literal.
    // Literals live for the whole program, so the views never dangle.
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

    // The composition root: the only place that chooses adapters. Driven
    // adapters first, then the core that uses them, then the driving
    // adapter that uses the core.
    // `main` owns all five objects, as plain local variables: no new, no
    // smart pointers. Each later object borrows earlier ones by reference.
    adapters::MemoryCourses courses;
    adapters::MemoryStudents students;
    adapters::StreamNotifier notifier{std::cout};  // messages go to the screen
    // The service sees the three adapters only as its three ports.
    core::EnrollmentService service{courses, students, notifier};
    // The console sees the service only as the driving port.
    adapters::Console console{service};

    for (const std::string_view line : script) {
        std::cout << "> " << line << '\n';
        // The notifier writes to std::cout while run is still working, so
        // a "notify ..." line appears before this command's reply.
        const std::string reply = console.run(line);  // may print notifications first
        std::cout << reply << '\n';
    }
}  // destroyed in reverse: console, service, notifier, students, courses
// [/snippet:main]
