#pragma once

#include <string>
#include <utility>
#include <vector>

#include "http_request.hpp"

namespace before {

// [snippet:before]
// Every part is a constructor parameter, in a fixed order.
// The straightforward version: one constructor takes all seven parts and
// stores them as given. It checks nothing, so any combination of values
// makes a request, and a caller must remember which position means what.
class HttpRequest final {
public:
    // The strings and the vector are taken by value and then moved into
    // the members (std::move hands over their contents instead of copying
    // them a second time). The three numbers and the flag are just copied.
    HttpRequest(std::string method, std::string url, std::vector<Header> headers,
                std::string body, int timeout_ms, int max_retries, bool follow_redirects)
        : method_{std::move(method)},
          url_{std::move(url)},
          headers_{std::move(headers)},
          body_{std::move(body)},
          timeout_ms_{timeout_ms},
          max_retries_{max_retries},
          follow_redirects_{follow_redirects} {}

    const std::string& method() const { return method_; }
    const std::string& url() const { return url_; }
    const std::vector<Header>& headers() const { return headers_; }
    const std::string& body() const { return body_; }
    int timeout_ms() const { return timeout_ms_; }
    int max_retries() const { return max_retries_; }
    bool follows_redirects() const { return follow_redirects_; }

private:
    std::string method_;
    std::string url_;
    std::vector<Header> headers_;
    std::string body_;
    int timeout_ms_;
    int max_retries_;
    bool follow_redirects_;
};
// [/snippet:before]

}  // namespace before
