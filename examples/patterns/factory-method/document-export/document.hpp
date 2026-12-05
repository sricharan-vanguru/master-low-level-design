#pragma once

#include <string>
#include <vector>

// [snippet:document]
struct Section {
    std::string heading;
    std::vector<std::string> paragraphs;
};

struct Document {
    std::string title;
    std::vector<Section> sections;
};
// [/snippet:document]
