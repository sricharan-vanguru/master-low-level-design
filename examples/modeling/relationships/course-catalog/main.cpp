// MOD-04 example: building a small course catalog.
//
// Ownership: main owns the instructors, courses, and department as local
// variables, declared so that each outlives everything that refers to it.
// Thread safety: single-threaded.
#include "course.hpp"
#include "department.hpp"

#include <iostream>
#include <memory>

using namespace lld::relationships;

int main() {
    // [snippet:usage]
    // Declared first, destroyed last: courses refer to instructors, and the
    // department refers to courses.
    const Instructor patel{"R. Patel"};
    const Instructor okafor{"J. Okafor"};

    // `patel` is passed by reference: the course stores its address.
    Course cpp{"CS101", "Programming in C++", patel};
    // Each {...} builds a Session in place: weekday, start hour, room.
    cpp.add_session({"Mon", 9, "B12"});
    cpp.add_session({"Thu", 14, "B12"});
    // std::make_unique<Exam>(120, 60) creates an Exam (120 minutes, worth
    // 60%) on the heap and returns the unique_ptr that owns it; the course
    // then takes that ownership.
    cpp.add_assessment(std::make_unique<Exam>(120, 60));
    cpp.add_assessment(std::make_unique<Project>(10, 40));

    Course data{"CS205", "Data Structures", okafor};
    data.add_session({"Tue", 11, "C3"});
    data.add_assessment(std::make_unique<Exam>(90, 100));

    // The department only records where cpp and data are: it owns neither.
    Department computing{"Computing"};
    computing.list(cpp);
    computing.list(data);
    computing.print_timetable(std::cout);

    // assessment_descriptions() returns a new vector; the range-for keeps it
    // alive until the loop ends.
    for (const auto& text : cpp.assessment_descriptions()) {
        std::cout << "CS101 assessment: " << text << '\n';
    }
    std::cout << "CS101 weights add up to " << cpp.total_weight_percent() << "%\n";

    cpp.change_lead(okafor);  // the association changes; neither object is destroyed
    std::cout << "CS101 is now led by " << cpp.lead().name() << '\n';
    // When main returns, the locals are destroyed in reverse order:
    // computing (which deletes nothing it lists), then data and cpp (each
    // deleting its own assessments), then okafor and patel. No pointer is
    // ever left pointing at an object that is already gone.
    // [/snippet:usage]
}
