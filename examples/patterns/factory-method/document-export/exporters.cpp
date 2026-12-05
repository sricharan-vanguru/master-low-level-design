#include "exporters.hpp"

#include <string>

std::string TextExporter::render(const Document& document) const {
    std::string out = document.title + '\n' + std::string(document.title.size(), '=') + '\n';
    for (const Section& section : document.sections) {
        out += '\n' + section.heading + '\n';
        for (const std::string& paragraph : section.paragraphs) {
            out += paragraph + '\n';
        }
    }
    return out;
}

std::string MarkdownExporter::render(const Document& document) const {
    std::string out = "# " + document.title + '\n';
    for (const Section& section : document.sections) {
        out += "\n## " + section.heading + '\n';
        for (const std::string& paragraph : section.paragraphs) {
            out += '\n' + paragraph + '\n';
        }
    }
    return out;
}

namespace {
std::string escaped(const std::string& text) {
    std::string out;
    for (const char c : text) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            default: out += c;
        }
    }
    return out;
}
}  // namespace

std::string HtmlExporter::render(const Document& document) const {
    std::string out = "<h1>" + escaped(document.title) + "</h1>\n";
    for (const Section& section : document.sections) {
        out += "<h2>" + escaped(section.heading) + "</h2>\n";
        for (const std::string& paragraph : section.paragraphs) {
            out += "<p>" + escaped(paragraph) + "</p>\n";
        }
    }
    return out;
}
