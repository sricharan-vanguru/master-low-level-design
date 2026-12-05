#pragma once

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "report_plugin.hpp"

namespace host {

// [snippet:registry]
// Owns one instance of each accepted plugin. Filled in at start-up,
// then only read, so a pointer from find() stays valid as long as the
// registry does.
class Registry {
public:
    // The answer to add: did the plugin get in, and a sentence saying so
    // or saying why not. A refusal is an ordinary result, not an
    // exception, so one bad plugin cannot stop start-up.
    struct Registration {
        bool accepted;
        std::string message;  // "accepted csv (API 2)", or why it was refused
    };
    // Checks the plugin's name, version, and factory, in that order; only
    // if all are fine does it call `create` and keep the new object. A
    // factory that throws or returns null is refused. Never throws for a
    // bad plugin. `info` is taken by value: add keeps what it needs.
    Registration add(report_api::PluginInfo info);

    // A pointer the caller may use but must not delete: the registry
    // still owns the plugin. Takes a std::string_view, so a caller can
    // pass "csv" or any piece of text without building a std::string.
    const report_api::ReportPlugin* find(std::string_view name) const;  // null if none
    std::vector<std::string> names() const;                             // sorted

private:
    // Name to plugin. Each std::unique_ptr owns one plugin object, which
    // is destroyed with the registry. std::map keeps its keys sorted,
    // which is why names() comes out sorted. std::less<> (with empty
    // angle brackets) lets find compare a std::string_view against the
    // std::string keys directly, without building a std::string first.
    std::map<std::string, std::unique_ptr<report_api::ReportPlugin>, std::less<>> plugins_;
};
// [/snippet:registry]

}  // namespace host
