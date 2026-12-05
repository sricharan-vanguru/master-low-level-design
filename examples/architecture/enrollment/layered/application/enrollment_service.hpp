#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

// Only declared here, so code that includes this header, such as the
// presentation layer, cannot reach the store or the outbox through it.
namespace infrastructure {
class MemoryStore;
class MailOutbox;
}  // namespace infrastructure

namespace application {

// [snippet:results]
// Results are in the application's own terms, so the presentation layer
// never needs a domain type. Each use case returns one of these plain
// values, and the console turns it into a sentence. They also add the
// cases the domain cannot know about, such as no_such_student: a Course
// only sees ids, while the service is the one that looks students up.
enum class AddCourseResult { added, already_exists, invalid_capacity };
enum class AddStudentResult { added, already_exists };

enum class EnrollStatus {
    seated,
    waitlisted,
    already_seated,
    already_waitlisted,
    no_such_student,
    no_such_course,
};
// The status plus the one extra fact a reply needs: the waitlist position.
struct EnrollResult {
    EnrollStatus status = EnrollStatus::no_such_course;
    std::size_t position = 0;  // place on the waitlist, from 1, when waitlisted
};

enum class DropStatus { left_seat, left_waitlist, not_in_course, no_such_course };
struct DropResult {
    DropStatus status = DropStatus::no_such_course;
    std::optional<std::string> promoted;  // who took the freed seat, if anyone
};

// What a "report" shows. These are copies of the data (plain strings and
// ints), not pointers into the store, so the caller can keep them as long
// as it likes and cannot change a course through them.
struct StudentLine {
    std::string id;
    std::string name;
};

struct CourseReport {
    std::string code;
    std::string title;
    int capacity = 0;
    std::vector<StudentLine> seated;
    std::vector<StudentLine> waitlist;
};
// [/snippet:results]

// [snippet:service]
// One public function per use case. Each finds what it needs, lets the
// domain decide, and tells the students; it holds no rules of its own.
class EnrollmentService {
public:
    // The store and the outbox must outlive the service. It borrows both:
    // main creates them, and the service only keeps their addresses.
    EnrollmentService(infrastructure::MemoryStore& store, infrastructure::MailOutbox& mail);

    // The use cases. None of them throws for a refusal; the result says why.
    // report returns an empty std::optional when there is no such course.
    AddCourseResult add_course(const std::string& code, int capacity, const std::string& title);
    AddStudentResult add_student(const std::string& id, const std::string& name);
    EnrollResult enroll(const std::string& student, const std::string& course);
    DropResult drop(const std::string& student, const std::string& course);
    std::optional<CourseReport> report(const std::string& course) const;

private:
    // Pointers to the classes that are only declared above. A pointer to a
    // declared-but-not-defined class is allowed, which is why this header
    // does not need to include the infrastructure headers.
    infrastructure::MemoryStore* store_;  // non-owning, never null
    infrastructure::MailOutbox* mail_;    // non-owning, never null
};
// [/snippet:service]

}  // namespace application
