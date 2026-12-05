#pragma once

#include <string>
#include <string_view>

#include "registry.hpp"

namespace app {

// Runs one text command against the registry and returns the reply.
std::string run_command(Registry& registry, std::string_view line);

}  // namespace app
