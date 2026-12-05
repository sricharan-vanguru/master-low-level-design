#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <vector>

#include "http_request.hpp"

// [snippet:builder]
// Collects a request's parts in any order, then checks them all at once.
// The builder is a separate, changeable object that holds the parts while
// they are being chosen. Only build() turns them into an HttpRequest, and
// only if every rule holds. The builder itself is an ordinary value: it can
// be copied, which lets one partly set-up builder serve as a template.
class RequestBuilder final {
public:
    // The parts every request needs are constructor parameters, so they
    // cannot be forgotten.
    RequestBuilder(Method method, std::string url);

    // Each step records one part and returns *this, so steps can be chained.
    // `*this` is the builder the step was called on, and the return type
    // RequestBuilder& is a reference to it (not a copy), so in
    // b.timeout(5s).retries(3) the second step runs on the same builder b.
    // header() and query() add one more entry each time they are called;
    // body(), json(), timeout(), and retries() replace the earlier value.
    RequestBuilder& header(std::string name, std::string value);
    RequestBuilder& bearer_token(const std::string& token);  // the Authorization header
    RequestBuilder& query(std::string name, std::string value);
    RequestBuilder& body(std::string content_type, std::string content);
    RequestBuilder& json(std::string content);  // body("application/json", content)
    RequestBuilder& timeout(std::chrono::milliseconds limit);
    RequestBuilder& retries(int count);
    RequestBuilder& no_redirects();

    // Checks every rule, including rules about combinations of parts.
    // Throws std::invalid_argument listing every problem it found. The
    // builder is unchanged, so a part that a later step replaces (the body,
    // the timeout, the retry count) can be corrected and built again.
    // `const`: build() only reads the parts, so the builder keeps them.
    // It returns the request by value: the caller owns the new HttpRequest.
    HttpRequest build() const;

private:
    // A body and its content type always travel together, so they are
    // one small struct.
    struct Body {
        std::string content_type;
        std::string content;
    };

    // The parts collected so far, as the steps recorded them. Nothing here
    // has been checked yet; that is build()'s job.
    Method method_;
    std::string url_;
    std::vector<Header> headers_;  // in the order they were added
    std::vector<Header> query_;    // name and value pairs, reusing Header
    // std::optional: empty until body() or json() is called, so "no body"
    // and "an empty body" are different things.
    std::optional<Body> body_;
    // The defaults for parts no step sets. 30'000 is 30000; the ' only
    // groups the digits for the reader. That is 30 seconds.
    std::chrono::milliseconds timeout_{30'000};
    int max_retries_ = 0;
    bool follow_redirects_ = true;
};
// [/snippet:builder]
