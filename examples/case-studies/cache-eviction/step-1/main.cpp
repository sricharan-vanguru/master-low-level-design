// The same requests, sent to three caches that differ only in their
// eviction policy. Each cache holds three rendered pages; the policy is
// chosen by name, as it would be from a configuration file.

#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "cache.hpp"
#include "make_policy.hpp"

using namespace evict;

namespace {

// [snippet:demo]
// One request: a put (store the page) if is_put is true, otherwise a get.
struct Request {
    bool is_put;
    std::string page;
};

// The nine requests every cache receives, in order, read across the rows:
// put home, put cart, put deals, get home, get home, get cart, put help,
// get deals, put faq.
const std::vector<Request> requests = {
    {true, "home"}, {true, "cart"},  {true, "deals"}, {false, "home"},
    {false, "home"}, {false, "cart"}, {true, "help"},  {false, "deals"},
    {true, "faq"},
};

// Sends the requests to a new cache of 3 that uses the named policy, then
// prints what was evicted, what is left, and the counts. The name goes
// through policy_kind and make_policy, as a name read from a
// configuration file would.
void run(std::string_view policy_name) {
    Cache<std::string, std::string> pages(3, make_policy<std::string>(policy_kind(policy_name)));
    std::string evicted;  // the evicted keys, each after a space
    for (const Request& request : requests) {
        if (!request.is_put) {
            // get is [[nodiscard]]; the value is not needed here, only the
            // effect on the policy and the counts, so it is cast to void.
            static_cast<void>(pages.get(request.page));
        } else if (const auto gone = pages.put(request.page, "<html>" + request.page + "</html>")) {
            // `else if (const auto gone = ...)` declares gone and tests it:
            // the branch runs only when put returned an evicted key, and
            // *gone reads that key.
            evicted += ' ' + *gone;
        }
    }
    // Which of the five pages the cache still holds. contains is used,
    // not get, because contains does not count as a use or a hit.
    std::string holds;
    for (const char* page : {"home", "cart", "deals", "help", "faq"}) {
        if (pages.contains(page)) holds += ' ' + std::string(page);
    }
    std::cout << policy_name << ": evicted" << evicted << "; holds" << holds << "; hits "
              << pages.stats().hits << ", misses " << pages.stats().misses << '\n';
}
// [/snippet:demo]

}  // namespace

int main() {
    for (const std::string_view name : {"lru", "lfu", "fifo"}) run(name);
}
