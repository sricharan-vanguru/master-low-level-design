#include "kv_store.hpp"

#include <utility>

namespace kv {

void Store::put(std::string key, std::string value) {
    rows_.insert_or_assign(std::move(key), std::move(value));
}

std::optional<std::string> Store::get(std::string_view key) const {
    const auto found = rows_.find(key);
    if (found == rows_.end()) {
        return std::nullopt;
    }
    return found->second;
}

std::vector<std::string> Store::keys(std::string_view prefix) const {
    std::vector<std::string> result;
    for (auto row = rows_.lower_bound(prefix);
         row != rows_.end() && row->first.starts_with(prefix); ++row) {
        result.push_back(row->first);
    }
    return result;
}

}  // namespace kv
