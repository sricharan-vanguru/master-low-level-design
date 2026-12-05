#include "export_file.hpp"

#include <memory>
#include <string>
#include <string_view>


// [snippet:export-file-impl]
// Two steps: drop the folders, then take what follows the last dot.
// substr on a string_view makes a smaller view of the same characters,
// so nothing is copied.
std::string_view extension_of(std::string_view file_name) {
    // The position of the last '/', or npos ("not found") if there is none.
    // `base` is then the bare file name: "notes/report.md" -> "report.md".
    const auto slash = file_name.find_last_of('/');
    const std::string_view base =
        slash == std::string_view::npos ? file_name : file_name.substr(slash + 1);
    // Searching only `base` is what makes "v1.2/README" have no extension:
    // its dot is in the folder name, which has already been dropped.
    const auto dot = base.rfind('.');
    if (dot == std::string_view::npos || dot == 0) {  // ".profile" has no extension
        return {};  // an empty view: ""
    }
    return base.substr(dot + 1);  // "backup.tar.gz" -> "gz"
}
// The client: it names no concrete exporter class. It asks the registry
// for one (which may throw std::invalid_argument), uses it once, and lets
// it go. `const std::unique_ptr` means this pointer is never reset or
// handed on; it owns the exporter until the end of the function.
std::string export_as(const ExporterRegistry& registry, const Document& document,
                      std::string_view format) {
    const std::unique_ptr<Exporter> exporter = registry.make(format);
    return exporter->render(document);
}  // the exporter is destroyed here; nobody else holds it

// The dialog's path: the same as export_as, after reading the format from
// the file name. A name with no extension asks for format "", which no
// registry can hold (add refuses an empty name), so it throws as unknown.
std::string export_to_file_name(const ExporterRegistry& registry, const Document& document,
                                std::string_view file_name) {
    return export_as(registry, document, extension_of(file_name));
}
// [/snippet:export-file-impl]
