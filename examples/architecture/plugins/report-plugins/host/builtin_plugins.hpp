#pragma once

#include <string>
#include <vector>

#include "registry.hpp"

namespace host {

// Adds every plugin built into this program; returns one message per plugin.
std::vector<std::string> add_builtin_plugins(Registry& registry);

}  // namespace host
