#include "memory_gateways.hpp"

namespace adapters {

bool MemoryCourses::add(const entities::Course& course) {
    return courses_.try_emplace(course.code(), course).second;
}

std::optional<entities::Course> MemoryCourses::find(const entities::CourseCode& code) const {
    const auto found = courses_.find(code);
    if (found == courses_.end()) return std::nullopt;
    return found->second;  // a copy: changing it does not change the store
}

void MemoryCourses::save(const entities::Course& course) {
    courses_.insert_or_assign(course.code(), course);
}

bool MemoryStudents::add(const entities::Student& student) {
    return students_.try_emplace(student.id, student).second;
}

std::optional<entities::Student> MemoryStudents::find(const entities::StudentId& id) const {
    const auto found = students_.find(id);
    if (found == students_.end()) return std::nullopt;
    return found->second;
}

}  // namespace adapters
