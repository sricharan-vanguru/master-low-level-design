#include "builtin_plugins.hpp"

#include <initializer_list>

#include "plugins.hpp"

namespace host {

// [snippet:builtins]
// The one place that lists the program's plugins. Adding one is a new
// library, its declaration in plugins.hpp, a line here, and two names in
// CMakeLists.txt (the plugin list and the host's links); nothing else in
// the host changes.
// Input: the registry to fill (borrowed by reference; the caller owns it).
// Result: the message from each add, in the order of the list, accepted
// or refused alike, so the caller can show what happened.
std::vector<std::string> add_builtin_plugins(Registry& registry) {
    std::vector<std::string> messages;
    // The braces make a std::initializer_list holding the three PluginInfo
    // values, in this order, and the loop visits each. Its items cannot
    // be changed, so add (which takes PluginInfo by value) gets a copy.
    for (const report_api::PluginInfo& info :
         {plugins::text_report(), plugins::csv_report(), plugins::markdown_report()}) {
        messages.push_back(registry.add(info).message);  // keep only the sentence
    }
    return messages;
}
// [/snippet:builtins]

}  // namespace host
