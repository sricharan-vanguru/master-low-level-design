#pragma once

#include <string>

#include "settings.hpp"

namespace before {

enum class Ui { text, html };

std::string settings_screen(Ui ui, const Settings& settings);
std::string login_screen(Ui ui);

}  // namespace before
