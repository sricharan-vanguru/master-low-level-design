#pragma once

#include <string>
#include <string_view>

#include "document.hpp"
#include "registry.hpp"

// [snippet:export-file]
// "notes/report.md" -> "md"; "" if the name has no extension.
// Only the part after the last '/' is looked at, and a name whose last
// dot is its first character (".profile") has no extension. The result is a view
// into `file_name`'s characters, not a copy, so it is valid only while
// the string that was passed in still exists.
std::string_view extension_of(std::string_view file_name);

// What both the command line and the "Save as" dialog call.
// export_as: render `document` in the named format ("md", ...).
// export_to_file_name: the same, with the format taken from the file
// name's extension ("out/notes.html" -> "html").
// Both take the registry by const reference: they only read it, asking it
// to make an exporter. Both throw std::invalid_argument, from
// registry.make, when the format is not registered.
std::string export_as(const ExporterRegistry& registry, const Document& document,
                      std::string_view format);
std::string export_to_file_name(const ExporterRegistry& registry, const Document& document,
                                std::string_view file_name);
// [/snippet:export-file]
