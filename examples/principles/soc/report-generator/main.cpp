// The same timesheet, through the tangled function and the separated design.
#include <iostream>
#include <sstream>

#include "before.hpp"
#include "report.hpp"

int main() {
    // [snippet:usage]
    // A small timesheet as one string. Lines next to each other in quotes
    // are joined into one string by the compiler. Line 1 is the header.
    // Line 9 has the letter O in "9:6O", not a zero, and line 10 has "one"
    // for the week, so both are skipped.
    const std::string timesheet =
        "person,week,worked\n"
        "Ana,1,10:00\n"
        "Ana,1,10:00\n"
        "Ana,1,10:00\n"
        "Ana,1,12:30\n"
        "Ben,1,7:45\n"
        "Ben,1,8:15\n"
        "Ana,2,8:00\n"
        "Cy,1,9:6O\n"
        "Ben,one,8:00\n";

    // A std::istringstream reads from a string as if it were a file. Reading
    // uses it up, so each run gets a fresh one made from the same text.
    std::istringstream first{timesheet};
    std::cout << "-- before --\n";
    before::overtime_report(first);

    // The new design: the caller chooses the input, the output stream, and
    // the format. Only the last argument differs between the two runs.
    std::istringstream second{timesheet};
    std::cout << "-- after, text --\n";
    run_overtime_report(second, std::cout, Format::text);

    std::istringstream third{timesheet};
    std::cout << "-- after, csv --\n";
    run_overtime_report(third, std::cout, Format::csv);
    // [/snippet:usage]
}
