#pragma once

#include <ostream>
#include <string>
#include <string_view>
#include <vector>

#include "events.hpp"
#include "repositories.hpp"

namespace app {

// [snippet:registry]
// The application layer of the aggregate page, now with storage behind
// the repository interfaces. Each command begins one unit of work, finds
// the aggregates it needs, lets the domain decide, adds the changed
// aggregates back, and commits. It never names a file or a map.
class Registry {
public:
    // Both must outlive this object.
    // The registry stores only their addresses. It is given a Storage
    // interface, so main can hand it a FileStorage and a test a
    // MemoryStorage, with no change to this class.
    Registry(store::Storage& storage, std::ostream& notifications)
        : storage_{&storage}, out_{&notifications} {}

    std::string add_course(std::string_view code, int capacity, const std::string& title);
    std::string add_student(std::string_view id);
    std::string enroll(std::string_view student, std::string_view course);
    std::string drop(std::string_view student, std::string_view course);
    // Queries: `const`, and they never commit.
    std::string load(std::string_view student) const;
    std::string report(std::string_view course) const;

private:
    void publish(const std::vector<domain::CourseEvent>& events);

    store::Storage* storage_;  // non-owning, never null
    std::ostream* out_;        // non-owning, never null
};
// [/snippet:registry]

}  // namespace app
