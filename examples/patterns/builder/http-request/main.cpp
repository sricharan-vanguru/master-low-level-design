#include <chrono>
#include <iostream>
#include <stdexcept>

#include "get.hpp"
#include "http_request.hpp"
#include "request_builder.hpp"

using namespace std::chrono_literals;

// [snippet:usage]
// `using namespace std::chrono_literals;` (above this snippet) is what lets
// 5s, 2s, and 0ms be written as durations.
int main() {
    // One statement: make a temporary builder, chain the steps on it, and
    // finish with build(). The temporary lives until the end of the
    // statement, which is after build() has returned the finished request,
    // so this is safe. `update` is the request, not the builder.
    const HttpRequest update = RequestBuilder{Method::put, "https://api.example.com/v1/orders/42"}
                                   .bearer_token("t0k3n")
                                   .query("dry_run", "true")
                                   .json(R"({"quantity": 2})")
                                   .timeout(5s)
                                   .retries(3)
                                   .build();
    std::cout << update.to_text() << '\n';
    // .count() turns the duration into a plain number of milliseconds:
    // 5s becomes 5000.
    std::cout << "timeout " << update.timeout().count() << " ms, retries "
              << update.max_retries() << "\n\n";

    // The designated initializer names only the options that change;
    // max_retries, not named, keeps its default of 0.
    const HttpRequest search =
        get("https://shop.example.com/search", {.timeout = 2s, .follow_redirects = false});
    std::cout << search.to_text();
    std::cout << "timeout " << search.timeout().count() << " ms, redirects "
              << (search.follows_redirects() ? "followed" : "not followed") << "\n\n";

    // A request that breaks three rules: a line break in a header value, a
    // zero timeout, and retries on a POST. build() throws once, and the
    // message lists all three. The steps themselves accept every value.
    try {
        RequestBuilder{Method::post, "https://api.example.com/v1/orders"}
            .header("X-Note", "hi\r\nX-Admin: yes")
            .json("{}")
            .timeout(0ms)
            .retries(3)
            .build();
    } catch (const std::invalid_argument& error) {
        std::cout << "error: " << error.what() << '\n';
    }
}
// [/snippet:usage]
