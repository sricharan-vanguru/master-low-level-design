#include "memory_courses.hpp"

namespace adapters {

// The whole adapter is three short translations from the port's promises
// to std::map calls. No rule about seats or waitlists appears here.

// try_emplace(key, value) inserts a copy of `course` only if no course
// has that code yet; if the code is taken it changes nothing. It returns
// a pair: an iterator to the entry, and a bool that is true only if it
// inserted. `.second` is that bool, which is exactly what add promises.
bool MemoryCourses::add(const domain::Course& course) {
    return courses_.try_emplace(course.code(), course).second;
}

// map::find returns an iterator: either one pointing at the entry, or
// end() if the code is not there. For a found entry, `found->second` is
// the stored Course (`first` is the key). Returning it builds an
// optional holding a copy, so the caller can change what it gets back
// without touching the map.
std::optional<domain::Course> MemoryCourses::find(const domain::CourseCode& code) const {
    const auto found = courses_.find(code);
    if (found == courses_.end()) return std::nullopt;
    return found->second;  // a copy: changing it does not change the store
}

// insert_or_assign replaces the course stored under this code with a
// copy of `course`. If the code was never added, it inserts it instead;
// the port does not say what save should do then, and the contract test
// does not check it. A map in memory cannot fail to write, so this save
// never reports a failure.
void MemoryCourses::save(const domain::Course& course) {
    courses_.insert_or_assign(course.code(), course);
}

}  // namespace adapters
