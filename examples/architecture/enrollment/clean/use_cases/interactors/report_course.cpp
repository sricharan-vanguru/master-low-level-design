#include "report_course.hpp"

#include <vector>

namespace use_cases {

namespace {

template <typename Ids>
std::vector<StudentLine> lines_for(const Ids& ids, const StudentGateway& students) {
    std::vector<StudentLine> lines;
    for (const entities::StudentId& id : ids) {
        // Every id in a course was registered, and students are never removed.
        const std::optional<entities::Student> student = students.find(id);
        lines.push_back({id, student ? student->name : std::string{"(unknown)"}});
    }
    return lines;
}

}  // namespace

ReportResponse ReportCourse::execute(const ReportRequest& request) const {
    const std::optional<entities::Course> found = courses_->find(request.course);
    if (!found) return {request.course, std::nullopt};
    return {request.course,
            CourseReport{found->title(), found->capacity(), lines_for(found->seated(), *students_),
                         lines_for(found->waitlist(), *students_)}};
}

}  // namespace use_cases
