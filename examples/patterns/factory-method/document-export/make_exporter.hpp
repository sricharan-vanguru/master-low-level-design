#pragma once

#include <memory>
#include <string_view>

#include "exporter.hpp"

// [snippet:factory-function]
// The one place that knows which class serves which format.
// Takes a format name ("txt", "md", or "html") and returns a brand-new
// exporter for it. The std::unique_ptr in the return type says the caller
// owns the new object: it is deleted when the caller's pointer goes away.
// std::string_view is a read-only view of characters, so a string literal
// or a std::string can be passed without copying it.
// Throws std::invalid_argument, naming the supported formats, for any other.
std::unique_ptr<Exporter> make_exporter(std::string_view format);
// [/snippet:factory-function]
