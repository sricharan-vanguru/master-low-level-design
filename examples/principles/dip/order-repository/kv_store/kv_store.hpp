#pragma once

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace kv {

// [snippet:store]
// A simulated client for a key-value database: string keys, string
// values. It stands in for a third-party library; this one keeps the rows
// in memory so the example runs anywhere.
class Store final {
public:
    void put(std::string key, std::string value);
    std::optional<std::string> get(std::string_view key) const;
    // The keys that start with prefix, in sorted order.
    std::vector<std::string> keys(std::string_view prefix) const;

private:
    std::map<std::string, std::string, std::less<>> rows_;
};
// [/snippet:store]

}  // namespace kv
