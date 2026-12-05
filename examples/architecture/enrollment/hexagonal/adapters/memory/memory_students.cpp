#include "memory_students.hpp"

namespace adapters {

bool MemoryStudents::add(const domain::Student& student) {
    return students_.try_emplace(student.id, student).second;
}

std::optional<domain::Student> MemoryStudents::find(const domain::StudentId& id) const {
    const auto found = students_.find(id);
    if (found == students_.end()) return std::nullopt;
    return found->second;
}

}  // namespace adapters
