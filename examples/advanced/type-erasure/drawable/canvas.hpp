#pragma once

#include <string>
#include <utility>
#include <vector>

namespace drawing {

// Records what is drawn, one command per line, so that programs and tests
// can show and check it.
class Canvas {
public:
    void add(std::string command) { commands_.push_back(std::move(command)); }
    [[nodiscard]] const std::vector<std::string>& commands() const noexcept { return commands_; }

private:
    std::vector<std::string> commands_;
};

}  // namespace drawing
