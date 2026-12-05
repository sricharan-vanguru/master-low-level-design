#pragma once

#include <string>
#include <string_view>

namespace students {
class Directory;
}  // namespace students

namespace enrollment {
class Enrollment;
}  // namespace enrollment

namespace console {

// [snippet:console]
// The registrar's console: the program's user interface. It turns a
// command line into a call on one module's public interface, and the
// result into a reply. It holds no rules.
class Console {
public:
    // Both must outlive the console.
    Console(students::Directory& students, enrollment::Enrollment& enrollment)
        : students_{&students}, enrollment_{&enrollment} {}

    // Runs one command line and returns the reply, "ok: ..." or "refused: ...".
    std::string run(std::string_view line);

private:
    students::Directory* students_;      // non-owning, never null
    enrollment::Enrollment* enrollment_;  // non-owning, never null
};
// [/snippet:console]

}  // namespace console
