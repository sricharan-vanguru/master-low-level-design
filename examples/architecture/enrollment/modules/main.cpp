#include <iostream>
#include <string>
#include <string_view>

#include "console/console.hpp"
#include "enrollment/enrollment.hpp"
#include "notifications/mailer.hpp"
#include "students/directory.hpp"

// [snippet:main]
int main() {
    // The same script as version 0; the output must be the same text.
    // A fixed array of read-only views of quoted text that lives for the
    // whole program, built at compile time (constexpr).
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

    // main is the only code that sees every module. It creates each
    // object before anything that borrows it, and connects the modules:
    // here it subscribes the mailer to enrollment's events.
    // All four are local variables that main owns; the modules only
    // borrow each other through references and pointers.
    students::Directory directory;
    notifications::Mailer mailer{std::cout};
    // registrar borrows directory, to ask whether students exist.
    enrollment::Enrollment registrar{directory};
    // The connection between modules. The lambda captures mailer by
    // reference ([&mailer]) and forwards every event to it. registrar keeps
    // the lambda in its listener list, so mailer must outlive registrar,
    // which it does: it was created first, so it is destroyed later.
    registrar.subscribe([&mailer](const enrollment::Event& event) { mailer.on(event); });
    // The console borrows the two modules it drives. It never sees mailer.
    console::Console terminal{directory, registrar};

    for (const std::string_view line : script) {
        std::cout << "> " << line << '\n';
        const std::string reply = terminal.run(line);  // may print notifications first
        std::cout << reply << '\n';
    }
}  // destroyed in reverse: terminal, registrar (and its listener), mailer, directory
// [/snippet:main]
