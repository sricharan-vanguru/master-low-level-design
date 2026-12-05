#include "palette.hpp"

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

void Palette::add(std::string name, std::unique_ptr<Shape> preset) {
    if (name.empty()) {
        throw std::invalid_argument{"a preset needs a name"};
    }
    if (!preset) {
        throw std::invalid_argument{"preset '" + name + "' is null"};
    }
    if (presets_.contains(name)) {
        throw std::invalid_argument{"preset '" + name + "' already exists"};
    }
    presets_.emplace(std::move(name), std::move(preset));
}

// [snippet:palette-impl]
// Find the preset (preset throws for an unknown name), then ask it to
// copy itself. clone() is virtual, so the preset's own class decides
// what kind of object the copy is: a Circle preset makes a Circle, a
// Group preset a Group with its own children. This file never names
// Circle, Label, or Group.
std::unique_ptr<Shape> Palette::make(std::string_view name) const {
    return preset(name).clone();
}

// find returns an iterator: either one pointing at the map entry, whose
// key is found->first and whose value is found->second, or end(), which
// means "not found". found->second is the std::unique_ptr<Shape>, and
// the * in front gives the Shape it points to, returned by reference.
// std::string{name} turns the view into a std::string so it can be
// joined with + into the error message.
const Shape& Palette::preset(std::string_view name) const {
    const auto found = presets_.find(name);
    if (found == presets_.end()) {
        throw std::invalid_argument{"no preset named '" + std::string{name} + "'"};
    }
    return *found->second;
}
// [/snippet:palette-impl]

std::vector<std::string> Palette::names() const {
    std::vector<std::string> out;
    for (const auto& entry : presets_) {
        out.push_back(entry.first);
    }
    return out;
}
