#pragma once

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "exporter.hpp"

// [snippet:registry]
// Formats are added at run time, so code that is not part of this file
// (a plugin, a test) can add one without editing it.
// The idea: instead of an `if` per format, keep a table with one row per
// format: the format's name, and a small function (a "maker") that creates
// a new exporter of that format each time it is called.
class ExporterRegistry final {
public:
    // A Maker is "any callable that takes nothing and returns a
    // std::unique_ptr<Exporter>". std::function can hold a lambda, a plain
    // function, or anything else that can be called that way, so each row
    // of the table can create a different class. An empty std::function
    // (for example one made from nullptr) holds nothing to call.
    using Maker = std::function<std::unique_ptr<Exporter>()>;

    // Throws std::invalid_argument for an empty name, an empty maker, or
    // a name that is already registered.
    void add(std::string format, Maker make);

    // A new exporter, owned by the caller. Throws std::invalid_argument,
    // naming the registered formats, for an unknown one or a maker that
    // returns null.
    std::unique_ptr<Exporter> make(std::string_view format) const;

    std::vector<std::string> formats() const;  // sorted

private:
    // The table: format name -> maker. A std::map keeps its keys sorted
    // and holds each key at most once. The third template argument,
    // std::less<>, is the comparison; this "transparent" form lets find()
    // compare a std::string_view with the std::string keys directly, so a
    // lookup does not have to build a std::string first.
    std::map<std::string, Maker, std::less<>> makers_;  // less<>: look up by string_view
};

// A registry with the three formats every build of the app has: "html",
// "md", and "txt". Returned by value: the caller gets its own registry and
// may add more formats to it.
ExporterRegistry standard_exporters();
// [/snippet:registry]
