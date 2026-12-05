#include "get.hpp"

#include <string>
#include <utility>

#include "request_builder.hpp"

// [snippet:get-impl]
// The simple front door is built on the builder, so every GET made this
// way passes the same checks in build(). The builder is a named local
// variable, which is what makes the `if` in the middle possible: a step can
// be applied or skipped, and the builder lives until the function returns.
HttpRequest get(std::string url, const GetOptions& options) {
    RequestBuilder builder{Method::get, std::move(url)};
    builder.timeout(options.timeout).retries(options.max_retries);
    // There is no step to turn redirects on (that is the default), so the
    // step is called only when the caller asked to turn them off.
    if (!options.follow_redirects) {
        builder.no_redirects();
    }
    return builder.build();
}
// [/snippet:get-impl]
