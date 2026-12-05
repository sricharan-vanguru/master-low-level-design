#pragma once

#include "report_plugin.hpp"

// [snippet:plugin-entry-points]
// One function per plugin. Each plugin's class is hidden in its .cpp
// file; this is all the host sees of it.
// Each function returns the plugin's PluginInfo: its name, the API version
// it was built against, and its factory. Calling one creates no plugin
// object yet; only calling the returned `create` does that. The version
// comments repeat what each function returns; test_plugins.cpp checks them.
namespace plugins {

report_api::PluginInfo text_report();      // built against version 2
report_api::PluginInfo csv_report();       // built against version 2
report_api::PluginInfo markdown_report();  // built against version 1

}  // namespace plugins
// [/snippet:plugin-entry-points]
