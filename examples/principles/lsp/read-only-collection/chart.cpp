#include "chart.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

Chart::Chart(std::string name, std::vector<ChartEntry> entries)
    : name_{std::move(name)}, entries_{std::move(entries)} {
    if (name_.empty()) throw std::invalid_argument{"a chart needs a name"};
    for (const ChartEntry& entry : entries_) {
        check_song(entry.song);
        if (entry.plays < 0) throw std::invalid_argument{"plays must not be negative"};
    }
    std::stable_sort(entries_.begin(), entries_.end(),
                     [](const ChartEntry& a, const ChartEntry& b) { return a.plays > b.plays; });
}
