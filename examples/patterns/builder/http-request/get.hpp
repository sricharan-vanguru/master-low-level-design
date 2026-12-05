#pragma once

#include <chrono>
#include <string>

#include "http_request.hpp"

// [snippet:get]
// For the common case, a GET with a few optional settings. Each field
// has a default, and a designated initializer names the ones a caller
// changes: get(url, {.timeout = 2s, .follow_redirects = false}).
// The defaults are the same as the builder's: 30 seconds (30'000 ms, the
// ' only groups digits), no retries, and redirects followed.
struct GetOptions {
    std::chrono::milliseconds timeout{30'000};
    int max_retries = 0;
    bool follow_redirects = true;
};

// Throws std::invalid_argument, as RequestBuilder::build() does.
// `= {}` is a default argument: get(url) on its own means "all defaults",
// as if the caller had written get(url, GetOptions{}).
HttpRequest get(std::string url, const GetOptions& options = {});
// [/snippet:get]
