#include "journal.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace atm {



void Journal::append(Entry entry) {
    const auto found = last_.find(entry.id);
    const Entry* previous = found == last_.end() ? nullptr : &entries_[found->second];
    if (previous == nullptr && !is_start(entry.stage)) {
        throw std::invalid_argument("a withdrawal starts at holding, a deposit at expecting: " + entry.id);
    }
    if (previous != nullptr && (is_start(entry.stage) || is_final(previous->stage))) {
        throw std::invalid_argument("out of order for " + entry.id + ": " + std::string(to_string(entry.stage)) +
                                    " after " + std::string(to_string(previous->stage)));
    }
    entries_.push_back(std::move(entry));
    try {
        last_[entries_.back().id] = entries_.size() - 1;
    } catch (...) {
        entries_.pop_back();  // an append that throws leaves the journal as it was
        throw;
    }
}

std::vector<Entry> Journal::open() const {
    std::vector<Entry> result;
    for (const auto& [id, at] : last_) {
        if (!is_final(entries_[at].stage)) result.push_back(entries_[at]);
    }
    return result;
}

std::string masked(const std::string& card) {
    return card.size() > 4 ? "****" + card.substr(card.size() - 4) : std::string("****");
}

}  // namespace atm
