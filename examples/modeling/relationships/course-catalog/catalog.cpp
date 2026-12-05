#include "course.hpp"
#include "department.hpp"

#include <ostream>
#include <stdexcept>

namespace lld::relationships {

std::string Exam::describe() const {
    return "exam (" + std::to_string(minutes_) + " minutes, " + std::to_string(weight_) + "%)";
}

std::string Project::describe() const {
    return "project (due week " + std::to_string(due_week_) + ", " + std::to_string(weight_) +
           "%)";
}

// [snippet:course-impl]
// Takes ownership of one assessment. A unique_ptr cannot be copied, only
// moved, so the caller must hand theirs over (std::make_unique gives a
// temporary that moves in by itself). A null pointer is refused before
// anything changes, so the course never stores an empty slot.
void Course::add_assessment(std::unique_ptr<Assessment> assessment) {
    // `!assessment` is true when the unique_ptr holds nothing (nullptr).
    if (!assessment) {
        throw std::invalid_argument("Course::add_assessment: null assessment");
    }
    // std::move passes ownership on again, from the parameter into the
    // vector. The parameter is left empty and is destroyed at the end of
    // the function without deleting anything.
    assessments_.push_back(std::move(assessment));
}

// Adds up the weights. The loop sees each element as a unique_ptr, and
// `const auto&` looks at it in place: a unique_ptr cannot be copied, so a
// plain `auto` here would not compile.
int Course::total_weight_percent() const {
    int total = 0;
    for (const auto& assessment : assessments_) {
        // `->` calls through the pointer. weight_percent is virtual, so the
        // call reaches Exam's or Project's version, whichever this one is.
        total += assessment->weight_percent();  // virtual call: Exam or Project
    }
    return total;
}
// [/snippet:course-impl]

std::vector<std::string> Course::assessment_descriptions() const {
    std::vector<std::string> out;
    out.reserve(assessments_.size());
    for (const auto& assessment : assessments_) {
        out.push_back(assessment->describe());
    }
    return out;
}

void Department::print_timetable(std::ostream& out) const {
    out << name_ << " timetable\n";
    for (const Course* course : courses_) {
        for (const Session& session : course->sessions()) {
            out << "  " << session.weekday << ' ' << session.start_hour << ":00 " << course->code()
                << " in " << session.room << " (" << course->lead().name() << ")\n";
        }
    }
}

}  // namespace lld::relationships
