#pragma once

#include <chrono>
#include <string>
#include <string_view>
#include <vector>

enum class Method { get, post, put, delete_ };

std::string_view to_string(Method method);

struct Header {
    std::string name;
    std::string value;
    bool operator==(const Header&) const = default;
};

// [snippet:request]
// A request that is ready to send. It has no public constructor: the
// only way to get one is RequestBuilder::build(), which checks it, so
// every HttpRequest is valid. It has getters and no setters, so it stays
// valid.
// This is the "product" of the Builder pattern: the finished object. It
// is a plain value: it can be copied and moved like a string.
class HttpRequest final {
public:
    Method method() const { return method_; }
    // The host comes from the URL, e.g. "api.example.com".
    const std::string& host() const { return host_; }
    // The target is what follows the host, e.g. "/v1/orders/42?dry_run=true".
    const std::string& target() const { return target_; }  // path and query
    const std::vector<Header>& headers() const { return headers_; }  // includes Host
    const std::string& body() const { return body_; }
    // std::chrono::milliseconds is a length of time with its unit in the
    // type, so a timeout cannot be confused with a count of retries.
    std::chrono::milliseconds timeout() const { return timeout_; }
    int max_retries() const { return max_retries_; }
    bool follows_redirects() const { return follow_redirects_; }

    // The request as text: a first line such as "PUT /v1/orders HTTP/1.1",
    // one "Name: value" line per header, an empty line, then the body.
    std::string to_text() const;  // as sent on the wire, HTTP/1.1

private:
    // `friend` gives RequestBuilder access to the private members, in
    // particular to the constructor below. No other code can call it.
    friend class RequestBuilder;
    // Private: only RequestBuilder::build() creates requests, and it calls
    // this only after every check has passed.
    HttpRequest(Method method, std::string host, std::string target, std::vector<Header> headers,
                std::string body, std::chrono::milliseconds timeout, int max_retries,
                bool follow_redirects);

    Method method_;
    std::string host_;
    std::string target_;
    std::vector<Header> headers_;
    std::string body_;
    std::chrono::milliseconds timeout_;
    int max_retries_;
    bool follow_redirects_;
};
// [/snippet:request]
