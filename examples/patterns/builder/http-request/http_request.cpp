#include "http_request.hpp"

#include <string>
#include <utility>

std::string_view to_string(Method method) {
    switch (method) {
        case Method::get: return "GET";
        case Method::post: return "POST";
        case Method::put: return "PUT";
        case Method::delete_: return "DELETE";
    }
    return "?";
}

HttpRequest::HttpRequest(Method method, std::string host, std::string target,
                         std::vector<Header> headers, std::string body,
                         std::chrono::milliseconds timeout, int max_retries, bool follow_redirects)
    : method_{method},
      host_{std::move(host)},
      target_{std::move(target)},
      headers_{std::move(headers)},
      body_{std::move(body)},
      timeout_{timeout},
      max_retries_{max_retries},
      follow_redirects_{follow_redirects} {}

std::string HttpRequest::to_text() const {
    std::string out = std::string{to_string(method_)} + ' ' + target_ + " HTTP/1.1\n";
    for (const Header& header : headers_) {
        out += header.name + ": " + header.value + '\n';
    }
    out += '\n';
    out += body_;
    return out;
}
