#include "registry.hpp"

#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "exporters.hpp"

// [snippet:registry-impl]
// Adds one row to the table. Both parameters are taken by value, so the
// registry gets its own copies, and std::move then hands them to the map
// without copying again. All the checks come first: a refused add leaves
// the table unchanged.
void ExporterRegistry::add(std::string format, Maker make) {
    // `!make` is true when the std::function is empty (it has nothing to
    // call), as when a caller passes nullptr.
    if (format.empty() || !make) {
        throw std::invalid_argument{"a format needs a name and a maker"};
    }
    // contains (C++20) asks "is this key in the map already?". Replacing
    // an existing format silently would hide a mistake, so it is refused.
    if (makers_.contains(format)) {
        throw std::invalid_argument{"format '" + format + "' is already registered"};
    }
    // emplace builds the new map entry from the two values in place.
    // After the moves, `format` and `make` are not used again.
    makers_.emplace(std::move(format), std::move(make));
}

// Looks the format up, runs its maker, and returns the new exporter.
// Throws std::invalid_argument for an unknown format (the message lists
// the known ones) and for a maker that returns a null pointer.
std::unique_ptr<Exporter> ExporterRegistry::make(std::string_view format) const {
    // find returns an iterator: a pointer-like position in the map. It
    // points at the matching entry, or equals makers_.end() if there is none.
    const auto found = makers_.find(format);
    if (found == makers_.end()) {
        // Build "html, md, txt" from the table itself: put ", " before
        // every name except the first (when `known` is still empty).
        std::string known;
        for (const std::string& name : formats()) {
            known += (known.empty() ? "" : ", ") + name;
        }
        throw std::invalid_argument{"unknown format '" + std::string{format} +
                                    "'; supported: " + known};
    }
    // A map entry is a pair: found->first is the format's name and
    // found->second is its Maker. The `()` after it calls the maker, which
    // creates a new exporter each time.
    std::unique_ptr<Exporter> exporter = found->second();
    // A maker could return an empty unique_ptr. Catch it here, naming the
    // format, rather than let the caller crash later on exporter->render.
    if (!exporter) {
        throw std::invalid_argument{"the maker for '" + found->first + "' returned nothing"};
    }
    // Ownership moves out to the caller; the registry keeps no pointer.
    return exporter;
}

// The registered names, in alphabetical order.
std::vector<std::string> ExporterRegistry::formats() const {
    std::vector<std::string> names;
    // Each `entry` is a name-and-maker pair; only the name is wanted.
    for (const auto& entry : makers_) {
        names.push_back(entry.first);  // a std::map is already sorted
    }
    return names;
}

// Each maker is a lambda: `[]` captures nothing, there are no parameters,
// and the body creates one exporter. The lambda is stored as a Maker and
// only runs later, each time make() is asked for that format.
ExporterRegistry standard_exporters() {
    ExporterRegistry registry;
    registry.add("txt", [] { return std::make_unique<TextExporter>(); });
    registry.add("md", [] { return std::make_unique<MarkdownExporter>(); });
    registry.add("html", [] { return std::make_unique<HtmlExporter>(); });
    return registry;
}
// [/snippet:registry-impl]
