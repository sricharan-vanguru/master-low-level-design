#include "registry.hpp"

#include <exception>
#include <utility>

namespace host {

// [snippet:add]
// Four cheap checks (a name, a free name, the version, a factory), each leaving at once. Only
// then is the plugin created, and it is refused if creating it throws or
// gives nothing. Nothing is added to plugins_ until every step passed, so
// a refused plugin leaves the registry unchanged.
Registry::Registration Registry::add(report_api::PluginInfo info) {
    const std::string name = info.name;  // a copy, used in every message
    // A small helper for every refusal, so they all read the same way:
    // refuse("why") gives {false, "refused csv: why"}. [&name] lets the
    // lambda read `name` without copying it. A plugin with no name is
    // called "a plugin" in the message, because there is no name to show.
    const auto refuse = [&name](const std::string& why) {
        return Registration{false, "refused " + (name.empty() ? "a plugin" : name) + ": " + why};
    };
    if (name.empty()) return refuse("it has no name");
    // count is 1 if the name is already a key, else 0: the first plugin
    // to register a name keeps it, and later ones are refused.
    if (plugins_.count(name) != 0) return refuse("the name is already taken");
    // Checked before create(): a plugin built for another version may not
    // even construct correctly against this program. Accepted: from
    // oldest_supported to version, both included (1 and 2 today).
    if (info.api_version < report_api::oldest_supported || info.api_version > report_api::version) {
        return refuse("built for API " + std::to_string(info.api_version) + "; this program supports " +
                      std::to_string(report_api::oldest_supported) + " to " +
                      std::to_string(report_api::version));
    }
    // An empty std::function holds nothing to call (calling it would throw
    // std::bad_function_call), and converts to false.
    if (!info.create) return refuse("it has no factory");

    // The first time any of the plugin's own code runs. `plugin` starts
    // empty (null) and receives the new object if create succeeds.
    std::unique_ptr<report_api::ReportPlugin> plugin;
    try {
        plugin = info.create();
    } catch (const std::exception& error) {
        // Any standard exception: its what() text explains the failure.
        return refuse(std::string{"it failed to start: "} + error.what());
    } catch (...) {
        // `...` catches anything else thrown, even `throw 42`, which has
        // no message to show.
        return refuse("it failed to start");
    }
    if (!plugin) return refuse("it created nothing");  // a factory returned null
    // Hand ownership to the map: std::move lets the new map entry take the
    // object over, and the local `plugin` is left null. The duplicate check
    // above means emplace always inserts here.
    plugins_.emplace(name, std::move(plugin));
    // The braces build a Registration: accepted, and the message.
    return {true, "accepted " + name + " (API " + std::to_string(info.api_version) + ")"};
}
// [/snippet:add]

const report_api::ReportPlugin* Registry::find(std::string_view name) const {
    const auto found = plugins_.find(name);
    return found == plugins_.end() ? nullptr : found->second.get();
}

std::vector<std::string> Registry::names() const {
    std::vector<std::string> names;
    for (const auto& entry : plugins_) names.push_back(entry.first);  // a std::map is sorted
    return names;
}

}  // namespace host
