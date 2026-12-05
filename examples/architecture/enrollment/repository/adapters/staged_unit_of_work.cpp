#include "staged_unit_of_work.hpp"

namespace adapters {

namespace {

// This unit's own change if there is one, else the committed value.
template <typename Key, typename Value>
std::optional<Value> look_up(const std::map<Key, Value>& changes,
                             const std::map<Key, Value>& committed, const Key& key) {
    if (const auto changed = changes.find(key); changed != changes.end()) return changed->second;
    if (const auto stored = committed.find(key); stored != committed.end()) return stored->second;
    return std::nullopt;
}

}  // namespace

// [snippet:staged-rules]
// Each repository function is one line that forwards to its owner's data.
// look_up (defined above this region) checks this unit's changes first and
// the committed tables second, and returns a copy of what it finds, or
// std::nullopt. So a command sees its own uncommitted changes, and nobody
// else does. owner_->committed_->courses reads "the courses in the
// storage's tables that this unit of work points at".
std::optional<domain::Course> StagedUnitOfWork::Courses::find(const domain::CourseCode& code) const {
    return look_up(owner_->changes_.courses, owner_->committed_->courses, code);
}

// Stages the course: only changes_ is touched, never the storage.
// insert_or_assign adds a new entry, or overwrites the entry with the same
// key, so adding the same course twice keeps the later version. It stores
// a copy of `course`.
void StagedUnitOfWork::Courses::add(const domain::Course& course) {
    owner_->changes_.courses.insert_or_assign(course.code(), course);
}

std::optional<domain::StudentLoad> StagedUnitOfWork::Loads::find(
    const domain::StudentId& student) const {
    return look_up(owner_->changes_.loads, owner_->committed_->loads, student);
}

void StagedUnitOfWork::Loads::add(const domain::StudentLoad& load) {
    owner_->changes_.loads.insert_or_assign(load.student(), load);
}

// Hands every staged change to the storage in one call. The order of the
// two lines is the whole rule:
//   - keep_ throws: the storage promised to keep nothing, the exception
//     leaves commit before the second line, so changes_ still holds every
//     staged change (and destroying the unit of work discards them).
//   - keep_ returns: the storage has kept everything, so the staged
//     changes are cleared, and a later commit sends only newer changes.
void StagedUnitOfWork::commit() {
    keep_(changes_);       // if this throws, the changes stay pending here
    changes_ = Tables{};   // kept: start the next batch empty
}
// [/snippet:staged-rules]

}  // namespace adapters
