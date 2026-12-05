#pragma once

#include <map>
#include <optional>
#include <string>

namespace students {

// [snippet:directory]
// The students module's whole public interface. It owns every student's
// id and name; other modules keep only ids and ask here for the rest.
class Directory {
public:
    // Registers a student under a unique id.
    // Returns false, and changes nothing, if the id is taken.
    bool add(const std::string& id, const std::string& name);

    // True if a student with this id was added. Enrollment asks this at
    // the start of every enroll.
    bool contains(const std::string& id) const;
    // The student's name, or an empty optional (std::nullopt) for an
    // unknown id. It returns a copy of the name, so the caller never holds
    // a reference into this module's map.
    std::optional<std::string> name_of(const std::string& id) const;

private:
    std::map<std::string, std::string> names_;  // id -> name
};
// [/snippet:directory]

}  // namespace students
