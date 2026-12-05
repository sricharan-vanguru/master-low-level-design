#pragma once

// FLAWED EXAMPLE (PRC-06, snippet 2): an exercise. Compiled to show that it
// builds without warnings; never run as a test. The problem is named on the
// page, in the hidden answer. Reworked in practice/smells/fixed/report_card.hpp.

#include <string>
#include <utility>
#include <vector>

namespace prc_smell_flawed {

// [snippet:flawed]
// FLAWED (exercise: find the problem; do not copy).
// A student's results for one course: plain data, with no functions.
struct Student {
    std::string name;
    std::vector<int> marks;  // each from 0 to 100
    bool resit = false;      // on a resit, the average counts as 40 at most
};

// Prints one line of a school's report card for each student.
class ReportCardPrinter {
public:
    explicit ReportCardPrinter(std::string school) : school_(std::move(school)) {}

    [[nodiscard]] std::string heading() const { return school_ + " report card"; }

    // "Ana: 62 pass". Every value here comes from the student.
    [[nodiscard]] std::string line_for(const Student& student) const {
        int average = 0;
        if (!student.marks.empty()) {
            int sum = 0;
            for (const int mark : student.marks) {
                sum += mark;
            }
            // Integer division: the average is rounded down.
            average = sum / static_cast<int>(student.marks.size());
        }
        if (student.resit && average > 40) {
            average = 40;
        }
        const bool passed = average >= 40;
        return student.name + ": " + std::to_string(average) + (passed ? " pass" : " fail");
    }

private:
    std::string school_;
};
// [/snippet:flawed]

}  // namespace prc_smell_flawed
