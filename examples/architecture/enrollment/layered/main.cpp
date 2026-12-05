#include <iostream>
#include <string>
#include <string_view>

#include "console.hpp"
#include "enrollment_service.hpp"
#include "mail_outbox.hpp"
#include "memory_store.hpp"

// [snippet:main]
int main() {
    // The same script as version 0; the output must be the same text.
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

    // main is the only code that sees every layer: it creates the
    // objects from the bottom up and connects them.
    // All four are plain local objects, so main owns them and nothing is
    // allocated with new. Each object is created after the ones it borrows,
    // which is what makes the "must outlive" rules hold.
    infrastructure::MemoryStore store;           // owns the courses and students
    infrastructure::MailOutbox mail{std::cout};  // borrows std::cout
    application::EnrollmentService service{store, mail};  // borrows store and mail
    presentation::Console console{service};               // borrows service

    for (const std::string_view line : script) {
        std::cout << "> " << line << '\n';
        const std::string reply = console.run(line);  // may print notifications first
        std::cout << reply << '\n';
    }
}  // destroyed in reverse: console, service, mail, store
// [/snippet:main]
