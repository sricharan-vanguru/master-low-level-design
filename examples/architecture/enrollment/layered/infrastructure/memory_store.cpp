#include "memory_store.hpp"

#include <string>
#include <utility>

namespace infrastructure {

bool MemoryStore::add_course(domain::Course course) {
    std::string code = course.code();
    return courses_.try_emplace(std::move(code), std::move(course)).second;
}

bool MemoryStore::add_student(domain::Student student) {
    std::string id = student.id;
    return students_.try_emplace(std::move(id), std::move(student)).second;
}

domain::Course* MemoryStore::find_course(const domain::CourseCode& code) {
    const auto found = courses_.find(code);
    return found == courses_.end() ? nullptr : &found->second;
}

const domain::Course* MemoryStore::find_course(const domain::CourseCode& code) const {
    const auto found = courses_.find(code);
    return found == courses_.end() ? nullptr : &found->second;
}

const domain::Student* MemoryStore::find_student(const domain::StudentId& id) const {
    const auto found = students_.find(id);
    return found == students_.end() ? nullptr : &found->second;
}

}  // namespace infrastructure
