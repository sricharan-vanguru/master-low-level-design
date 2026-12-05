#pragma once

#include <map>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

#include "course.hpp"
#include "events.hpp"
#include "ids.hpp"
#include "student_load.hpp"

namespace app {

// [snippet:registry]
// The application layer: one function per use case. It turns text into
// value objects, loads the aggregates it needs, lets the domain decide,
// keeps the changes, and then publishes the events. To keep the example
// short it also words the replies; earlier pages keep that apart.
// Every use case takes plain text and returns a reply line starting with
// "ok:" or "refused:". Bad input is a refusal, never an exception.
class Registry {
public:
    // `notifications` receives one line per event and must outlive this object.
    // The stream is taken by reference and its address stored, so the
    // registry writes to the caller's stream (std::cout in main, a string
    // stream in the tests) without owning it.
    explicit Registry(std::ostream& notifications) : out_{&notifications} {}

    std::string add_course(std::string_view code, int capacity, const std::string& title);
    std::string add_student(std::string_view id);
    std::string enroll(std::string_view student, std::string_view course);
    std::string drop(std::string_view student, std::string_view course);
    // Read-only queries; `const` promises they change nothing.
    std::string load(std::string_view student) const;
    std::string report(std::string_view course) const;

private:
    // Writes one notification line per event, in order. Called only after a
    // change has been kept.
    void publish(const std::vector<domain::CourseEvent>& events);

    // One map per aggregate type, keyed by the root's id. The repository
    // page puts these behind interfaces. The maps own the aggregates by
    // value; an aggregate lives exactly as long as its map entry.
    std::map<domain::CourseCode, domain::Course> courses_;
    std::map<domain::StudentId, domain::StudentLoad> loads_;
    // A pointer rather than a reference member, so Registry stays
    // assignable; it is set from a reference, so it is never null.
    std::ostream* out_;  // non-owning, never null
};
// [/snippet:registry]

}  // namespace app
