#include "request_builder.hpp"

#include <cctype>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {
// Header names are case-insensitive in HTTP.
bool same_name(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) !=
            std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

// ASCII only, whatever the program's locale.
bool letter_or_digit(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

// HTTP allows more; this client accepts letters, digits, and '-' in header names.
bool valid_name(std::string_view name) {
    if (name.empty()) {
        return false;
    }
    for (const char c : name) {
        if (!letter_or_digit(c) && c != '-') {
            return false;
        }
    }
    return true;
}

bool has_line_break(std::string_view text) {
    return text.find_first_of("\r\n") != std::string_view::npos;
}

// A space or a control character, such as a line break or a NUL byte.
bool has_space_or_control(std::string_view text) {
    for (const char c : text) {
        const auto byte = static_cast<unsigned char>(c);
        if (byte <= 0x20 || byte == 0x7F) {
            return true;
        }
    }
    return false;
}

// Keeps letters, digits, and -._~ and writes every other byte as %XX.
std::string percent_encoded(std::string_view text) {
    static constexpr char hex[] = "0123456789ABCDEF";
    std::string out;
    for (const char c : text) {
        const auto byte = static_cast<unsigned char>(c);
        if (letter_or_digit(c) || c == '-' || c == '.' || c == '_' || c == '~') {
            out += c;
        } else {
            out += '%';
            out += hex[byte >> 4];
            out += hex[byte & 0x0F];
        }
    }
    return out;
}

std::string joined(const std::vector<std::string>& parts, std::string_view separator) {
    std::string out;
    for (const std::string& part : parts) {
        if (!out.empty()) {
            out += separator;
        }
        out += part;
    }
    return out;
}
}  // namespace

// [snippet:steps]
// Every step below has the same shape: store one part in a member, then
// `return *this;` so the next step can be chained on the same builder.
// None of them checks anything; the URL is kept exactly as given.
RequestBuilder::RequestBuilder(Method method, std::string url)
    : method_{method}, url_{std::move(url)} {}

// Adds one header at the end of the list; calling it twice adds two.
// The name and value were taken by value, so std::move hands their
// contents to the new Header instead of copying them again.
RequestBuilder& RequestBuilder::header(std::string name, std::string value) {
    headers_.push_back({std::move(name), std::move(value)});
    return *this;
}

// A shortcut that writes the header in the one correct form, e.g.
// "Authorization: Bearer t0k3n". It returns what header() returns: *this.
RequestBuilder& RequestBuilder::bearer_token(const std::string& token) {
    return header("Authorization", "Bearer " + token);
}

// Records one query parameter, unencoded; build() encodes it and adds it
// to the URL's target as ?name=value or &name=value.
RequestBuilder& RequestBuilder::query(std::string name, std::string value) {
    query_.push_back({std::move(name), std::move(value)});
    return *this;
}

// Sets (or replaces) the body: assigning to the std::optional fills it,
// so body_ now holds a value. A second call overwrites the first.
RequestBuilder& RequestBuilder::body(std::string content_type, std::string content) {
    body_ = Body{std::move(content_type), std::move(content)};
    return *this;
}

// One step that sets two parts that belong together: the content and its
// content type.
RequestBuilder& RequestBuilder::json(std::string content) {
    return body("application/json", std::move(content));
}

// The last three steps replace one setting each.
RequestBuilder& RequestBuilder::timeout(std::chrono::milliseconds limit) {
    timeout_ = limit;
    return *this;
}

RequestBuilder& RequestBuilder::retries(int count) {
    max_retries_ = count;
    return *this;
}

RequestBuilder& RequestBuilder::no_redirects() {
    follow_redirects_ = false;
    return *this;
}
// [/snippet:steps]

// [snippet:build]
// Turns the recorded parts into a finished request, or refuses.
// It works in two phases. First it assembles everything (host, target,
// headers, body) while writing each broken rule into `problems` instead of
// stopping at the first one. Then, only if `problems` is empty, it creates
// the HttpRequest. Throws std::invalid_argument naming every problem, in
// the order the checks run. Being const, it never changes the builder.
HttpRequest RequestBuilder::build() const {
    std::vector<std::string> problems;  // one entry per broken rule

    // The host and the target (path and query) come from the URL.
    // A std::string_view is a read-only window onto url_'s characters:
    // searching and slicing it (substr) makes no copies.
    const std::string_view url = url_;
    // `start` is where the host begins: just after the scheme, which is 8
    // characters for "https://" and 7 for "http://". 0 means "no scheme".
    std::size_t start = 0;
    if (url.starts_with("https://")) {
        start = 8;
    } else if (url.starts_with("http://")) {
        start = 7;
    }
    std::string host;
    std::string target = "/";  // used when the URL has no path at all
    if (start == 0) {
        problems.push_back("the URL must start with http:// or https://");
    } else if (has_space_or_control(url) || url.find('#') != std::string_view::npos) {
        // A line break here would end the request line early and inject headers.
        problems.push_back("the URL must not contain spaces, control characters, or '#'");
    } else {
        // The host runs from `start` to the first '/' or '?' after it.
        // find_first_of returns std::string_view::npos ("not found") when
        // there is neither; then end - start is a huge number, and substr
        // simply takes the rest of the URL as the host.
        const std::size_t end = url.find_first_of("/?", start);
        host = std::string{url.substr(start, end - start)};
        // Everything from `end` on is the target. A URL such as
        // "https://a.example?x=1" has a query but no path, so a "/" is put
        // in front: the target becomes "/?x=1".
        if (end != std::string_view::npos) {
            target = url[end] == '?' ? "/" + std::string{url.substr(end)}
                                     : std::string{url.substr(end)};
        }
        if (host.empty()) {
            problems.push_back("the URL has no host");  // e.g. "https:///search"
        } else if (host.find('@') != std::string::npos) {
            problems.push_back("the URL must not contain a user name or password");
        }
    }
    // Append each query parameter to the target. The first separator is '?'
    // unless the target already has one (from the URL, or from an earlier
    // parameter); after that it is '&'. Encoding keeps a space, '&', or '='
    // in a value from breaking the query apart: "a b" is sent as "a%20b".
    for (const Header& parameter : query_) {
        if (parameter.name.empty()) {
            problems.push_back("a query parameter needs a name");
        }
        target += target.find('?') == std::string::npos ? '?' : '&';
        target += percent_encoded(parameter.name) + '=' + percent_encoded(parameter.value);
    }

    // Host, Content-Type, and Content-Length are worked out here, never set by hand.
    // The finished header list starts with Host, then the caller's headers
    // in the order they were added, then the two body headers.
    std::vector<Header> headers{{"Host", host}};
    for (const Header& header : headers_) {
        // At most one problem about the name (the if / else if chain stops
        // at the first match), plus, separately, one about the value.
        // same_name ignores upper and lower case, so "content-type" is
        // caught as well as "Content-Type".
        if (!valid_name(header.name)) {
            problems.push_back("'" + header.name + "' is not a valid header name");
        } else if (same_name(header.name, "Host") || same_name(header.name, "Content-Length")) {
            problems.push_back(header.name + " is set by build(), not by hand");
        } else if (same_name(header.name, "Content-Type")) {
            problems.push_back("set Content-Type with body() or json()");
        }
        // A line break in a value would let the rest of it be sent as an
        // extra header, as in "hi\r\nX-Admin: yes".
        if (has_line_break(header.value)) {
            problems.push_back("the value of header " + header.name + " contains a line break");
        }
        headers.push_back(header);  // a copy: build() must leave headers_ as it was
    }
    std::string content;
    // `if (body_)` is true when the optional holds a Body, that is, when
    // body() or json() was called. body_-> reaches the Body inside it.
    if (body_) {
        // A rule about a combination of two parts: the method and the body.
        if (method_ == Method::get) {
            problems.push_back("a GET request cannot have a body");
        }
        if (body_->content_type.empty() || has_line_break(body_->content_type)) {
            problems.push_back("a body needs a content type on one line");
        }
        headers.push_back({"Content-Type", body_->content_type});
        // The length is counted here, from the content itself, so it is
        // always right: {"quantity": 2} is 15 characters, so "15".
        headers.push_back({"Content-Length", std::to_string(body_->content.size())});
        content = body_->content;  // copied, again so that the builder keeps its body
    }

    // Rules about the other settings, alone and together.
    if (timeout_ <= std::chrono::milliseconds::zero()) {
        problems.push_back("the timeout must be positive");
    }
    if (max_retries_ < 0 || max_retries_ > 10) {
        problems.push_back("retries must be between 0 and 10");
    }
    // Retrying a POST could, for example, place the same order twice.
    if (max_retries_ > 0 && method_ == Method::post) {
        problems.push_back("a POST request is not idempotent, so it cannot be retried");
    }

    // Phase two. Any problem at all: throw one exception whose message
    // lists them all, joined with "; ". No HttpRequest is made.
    if (!problems.empty()) {
        throw std::invalid_argument{"cannot build the request: " + joined(problems, "; ")};
    }
    // Every rule holds. build() may call the private constructor because
    // HttpRequest names RequestBuilder as a friend. host, target, headers,
    // and content are local variables that are not used again, so they are
    // moved into the request; the members of the builder are only read.
    return HttpRequest{method_,         std::move(host), std::move(target), std::move(headers),
                       std::move(content), timeout_,     max_retries_,      follow_redirects_};
}
// [/snippet:build]
