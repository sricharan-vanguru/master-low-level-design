#include "students/directory.hpp"

namespace students {

bool Directory::add(const std::string& id, const std::string& name) {
    return names_.try_emplace(id, name).second;
}

bool Directory::contains(const std::string& id) const {
    return names_.find(id) != names_.end();
}

std::optional<std::string> Directory::name_of(const std::string& id) const {
    const auto found = names_.find(id);
    if (found == names_.end()) return std::nullopt;
    return found->second;
}

}  // namespace students
