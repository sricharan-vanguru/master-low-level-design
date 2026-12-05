#pragma once

// PRC-06, snippet 2 reworked: the average and the pass rule live with the
// student's data; the printer only lays out text.
// Ownership: Student owns its name and marks by value. Thread safety: none.

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace prc_smell_fixed {

// [snippet:fixed]
// A student's results for one course. The rules about marks live here, next
// to the marks, so every screen that needs an average asks for it.
class Student {
public:
    // Throws std::invalid_argument for a mark outside 0 to 100.
    Student(std::string name, std::vector<int> marks, bool resit)
        : name_(std::move(name)), marks_(std::move(marks)), resit_(resit) {
        for (const int mark : marks_) {
            if (mark < 0 || mark > 100) {
                throw std::invalid_argument("a mark must be from 0 to 100");
            }
        }
    }

    [[nodiscard]] const std::string& name() const { return name_; }

    // Rounded down; 0 with no marks; at most 40 on a resit.
    [[nodiscard]] int average() const {
        if (marks_.empty()) {
            return 0;
        }
        int sum = 0;
        for (const int mark : marks_) {
            sum += mark;
        }
        const int average = sum / static_cast<int>(marks_.size());
        return resit_ && average > 40 ? 40 : average;
    }

    [[nodiscard]] bool passed() const { return average() >= 40; }

private:
    std::string name_;
    std::vector<int> marks_;
    bool resit_;
};

class ReportCardPrinter {
public:
    explicit ReportCardPrinter(std::string school) : school_(std::move(school)) {}

    [[nodiscard]] std::string heading() const { return school_ + " report card"; }

    // Layout only: what to print, not how a result is worked out.
    [[nodiscard]] std::string line_for(const Student& student) const {
        return student.name() + ": " + std::to_string(student.average()) +
               (student.passed() ? " pass" : " fail");
    }

private:
    std::string school_;
};
// [/snippet:fixed]

}  // namespace prc_smell_fixed
