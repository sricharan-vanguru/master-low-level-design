#include <iostream>
#include <string>
#include <string_view>

#include "add_course.hpp"
#include "add_student.hpp"
#include "console_controller.hpp"
#include "drop_student.hpp"
#include "enroll_student.hpp"
#include "memory_gateways.hpp"
#include "report_course.hpp"
#include "stream_notifier.hpp"

// [snippet:main]
// The outermost ring: main, std::cout, and the script. It is the only
// code that knows every ring, and it wires them together.
int main() {
    // The same script as version 0; the output must be the same text.
    // A fixed array of read-only text views. The quoted strings live for
    // the whole program, so the views never dangle; constexpr means the
    // array is built at compile time.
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

    // The outer-ring adapters, created first because everything below
    // borrows them. main owns them as ordinary local variables: no new, no
    // smart pointers. The notifier writes each message to std::cout.
    adapters::MemoryCourses courses;
    adapters::MemoryStudents students;
    adapters::StreamNotifier notifier{std::cout};

    // One object per use case, each given only the gateways it needs.
    // Each constructor takes references and keeps pointers, so these
    // objects borrow the adapters above and must not outlive them.
    use_cases::AddCourse add_course{courses};
    use_cases::AddStudent add_student{students};
    use_cases::EnrollStudent enroll{students, courses, notifier};
    use_cases::DropStudent drop{courses, notifier};
    use_cases::ReportCourse report{courses, students};

    // The inner braces build a UseCaseInputs struct of five references,
    // in the struct's member order. Each interactor is passed as the input
    // boundary it implements, so the controller sees only the interfaces.
    console::ConsoleController controller{{add_course, add_student, enroll, drop, report}};

    // Echo each command, run it, and print the reply. A string_view is
    // cheap to copy, so the loop takes each line by value.
    for (const std::string_view line : script) {
        std::cout << "> " << line << '\n';
        const std::string reply = controller.run(line);  // may print notifications first
        std::cout << reply << '\n';
    }
}  // destroyed in reverse order of creation, borrowers first
// [/snippet:main]
