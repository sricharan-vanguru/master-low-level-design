#pragma once

#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

// The same palette when the set of shape kinds is closed and small: plain
// value types in a std::variant. Copying a preset is ordinary assignment;
// there is no clone() and no separate heap object per shape.
namespace values {

// [snippet:values]
// Plain structs: every member copies itself, so `Dot copy = dot;` is a
// full, independent copy. No base class, no virtual functions.
struct Dot {
    int x = 0;
    int y = 0;
    int radius = 1;
    std::string colour;
};

struct Note {
    int x = 0;
    int y = 0;
    std::string text;
};

// An Item holds exactly one of the listed types: a Dot or a Note. It is
// a value stored inside the Item itself, not a pointer to a separate
// object, so copying an Item copies whichever struct it holds.
using Item = std::variant<Dot, Note>;  // adding a kind means editing this line

// The palette again, holding Items by value. No unique_ptr, no clone().
class Palette final {
public:
    // try_emplace inserts only if the name is not in the map yet. It
    // returns a pair; .second is true if it inserted and false if the
    // name was already taken, and in that case nothing is stored and
    // this throws std::invalid_argument.
    void add(const std::string& name, Item preset) {
        if (!presets_.try_emplace(name, std::move(preset)).second) {
            throw std::invalid_argument{"preset '" + name + "' already exists"};
        }
    }

    // A copy of the stored preset. Throws std::invalid_argument for an
    // unknown name.
    Item make(const std::string& name) const {
        const auto found = presets_.find(name);
        if (found == presets_.end()) {
            throw std::invalid_argument{"no preset named '" + name + "'"};
        }
        return found->second;  // a copy, because Item is a value
    }

private:
    std::map<std::string, Item> presets_;
};
// [/snippet:values]

}  // namespace values
