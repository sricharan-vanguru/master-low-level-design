#include <memory>
#include <string>

#include "plugins.hpp"

namespace plugins {

namespace {

class TextReport final : public report_api::ReportPlugin, public report_api::HasFileExtension {
public:
    std::string render(const report_api::Roster& roster) const override {
        std::string out = roster.course + " " + roster.title + " (" +
                          std::to_string(roster.capacity) + " seats)\n";
        for (const report_api::Row& row : roster.rows) {
            out += "  " + row.student + "  " + row.place + '\n';
        }
        return out;
    }
    std::string_view file_extension() const override { return ".txt"; }
};

}  // namespace

report_api::PluginInfo text_report() {
    return {"text", 2, [] { return std::make_unique<TextReport>(); }};
}

}  // namespace plugins
