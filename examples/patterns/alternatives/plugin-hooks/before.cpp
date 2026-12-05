#include "before.hpp"

#include <stdexcept>
#include <utility>

namespace before {

void LinePlugin::before_save(Document& document) {
    for (std::string& line : document.lines) {
        edit_line(line);
    }
}

void TrimPlugin::edit_line(std::string& line) { trim_trailing(line); }

ExpandTabsPlugin::ExpandTabsPlugin(int width) : width_{width} {
    if (width < 1) {
        throw std::invalid_argument{"ExpandTabsPlugin: width must be at least 1"};
    }
}

void ExpandTabsPlugin::edit_line(std::string& line) { expand_tabs(line, width_); }

void CollapseBlankLinesPlugin::before_save(Document& document) { collapse_blank_lines(document.lines); }

void TrimAndCountPlugin::after_save(const Document& document, const std::string& /*text*/) {
    words_ = word_count(document);
}

SavedVersions::SavedVersions(std::size_t limit) : limit_{limit} {
    if (limit == 0) {
        throw std::invalid_argument{"SavedVersions: limit must be at least 1"};
    }
}

void SavedVersions::add(std::string text) {
    if (size() == limit_) {
        erase(begin());
    }
    push_back(std::move(text));
}

void Editor::add(std::unique_ptr<EditorPlugin> plugin) {
    if (!plugin) {
        throw std::invalid_argument{"Editor::add: null plugin"};
    }
    plugins_.push_back(std::move(plugin));
}

std::string Editor::save(Document document) const {
    for (const auto& plugin : plugins_) {
        plugin->before_save(document);
    }
    const std::string text = joined(document);
    for (const auto& plugin : plugins_) {
        plugin->after_save(document, text);
    }
    return text;
}

}  // namespace before
