#pragma once

#include <string>

#include "document.hpp"

namespace before {

// The command-line tool: `export report.doc md`.
std::string export_for_command_line(const Document& document, const std::string& format);

// The "Save as" dialog: the format comes from the file name.
std::string export_for_save_dialog(const Document& document, const std::string& file_name);

}  // namespace before
