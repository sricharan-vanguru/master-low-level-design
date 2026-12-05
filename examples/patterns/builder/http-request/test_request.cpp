#include <chrono>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "before.hpp"
#include "get.hpp"
#include "http_request.hpp"
#include "lld_test.hpp"
#include "request_builder.hpp"

using namespace std::chrono_literals;

namespace {
const std::string orders = "https://api.example.com/v1/orders";

// The message build() throws, or "built" if it did not throw.
std::string problems_of(const RequestBuilder& builder) {
    try {
        builder.build();
    } catch (const std::invalid_argument& error) {
        return error.what();
    }
    return "built";
}

bool mentions(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}
}  // namespace

// [snippet:before-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_EQ(actual, expected) records a
// failure, printing both values, if they differ. They come from the site's
// small test header, lld_test.hpp. `orders` is a string defined at the top
// of this file: "https://api.example.com/v1/orders".
//
// Seven positional parameters. Two are ints, and this call swaps them.
// {{"Authorization", "Bearer t0k3n"}} is a vector holding one Header (the
// outer braces make the vector, the inner ones the Header). R"(...)" is a
// raw string literal: everything between the brackets is taken as written,
// so the quotes inside need no backslashes.
LLD_TEST(before_positional_arguments_compile_in_the_wrong_order) {
    const before::HttpRequest request{"PUT", orders + "/42", {{"Authorization", "Bearer t0k3n"}},
                                      R"({"quantity": 2})", 3, 5000, true};
    // The author meant a 5000 ms timeout and 3 retries.
    // The checks pass, which is the problem: the compiler accepted the swap,
    // and the request really has a 3 ms timeout and 5000 retries.
    LLD_CHECK_EQ(request.timeout_ms(), 3);
    LLD_CHECK_EQ(request.max_retries(), 5000);
}

// Nothing checks the parts, alone or together.
// The URL has no "https://", the GET has a body with no content type, and
// the timeout is 0, yet the request is made and holds exactly those values.
LLD_TEST(before_any_combination_is_accepted) {
    const before::HttpRequest request{"GET", "api.example.com/search", {}, "{}", 0, 0, true};
    LLD_CHECK_EQ(request.method(), std::string{"GET"});  // a GET with a body,
    LLD_CHECK_EQ(request.body(), std::string{"{}"});     // no content type,
    LLD_CHECK_EQ(request.timeout_ms(), 0);               // no scheme, and no time limit
}
// [/snippet:before-tests]

// [snippet:tests]
// Two helpers defined at the top of this file: problems_of(builder) calls
// build() and returns the message of the std::invalid_argument it throws,
// or "built" if it throws nothing; mentions(text, part) is true if `part`
// appears somewhere in `text`. LLD_CHECK_THROWS(expression, type), used at
// the end, fails the test unless the expression throws that type.
//
// static_assert is checked by the compiler, not when the tests run: if a
// rule about the types ever stops holding, this file stops compiling.
// is_constructible_v asks "could code outside the class call a constructor
// with these argument types?"; for HttpRequest the answer must be no,
// because its constructor is private.
static_assert(!std::is_default_constructible_v<RequestBuilder>);  // method and URL are required
static_assert(!std::is_constructible_v<HttpRequest, Method, std::string, std::string,
                                       std::vector<Header>, std::string,
                                       std::chrono::milliseconds, int, bool>);  // only build()
static_assert(std::is_copy_constructible_v<HttpRequest>);  // a built request is a value

// Proves build() works out the derived parts: the target from the URL, the
// Host header, Content-Type from json(), and Content-Length from the body
// ({"sku": "A1"} is 13 characters). The header order is fixed: Host, the
// caller's headers, then the two body headers.
LLD_TEST(build_assembles_the_whole_request) {
    const HttpRequest request = RequestBuilder{Method::post, orders}
                                    .bearer_token("t0k3n")
                                    .json(R"({"sku": "A1"})")
                                    .timeout(5s)
                                    .build();
    LLD_CHECK_EQ(request.to_text(), std::string{"POST /v1/orders HTTP/1.1\n"
                                                "Host: api.example.com\n"
                                                "Authorization: Bearer t0k3n\n"
                                                "Content-Type: application/json\n"
                                                "Content-Length: 13\n"
                                                "\n"
                                                R"({"sku": "A1"})"});
    LLD_CHECK(request.timeout() == 5000ms);
    LLD_CHECK_EQ(request.max_retries(), 0);  // the defaults apply to what was not set
    LLD_CHECK(request.follows_redirects());
}

// The same three steps in two different orders give the same request,
// because build() decides the layout, not the order of the steps. (Two
// header() calls would still keep the order in which they were made.)
LLD_TEST(the_steps_can_come_in_any_order) {
    const HttpRequest a =
        RequestBuilder{Method::put, orders + "/7"}.json("{}").retries(2).bearer_token("t").build();
    const HttpRequest b =
        RequestBuilder{Method::put, orders + "/7"}.bearer_token("t").retries(2).json("{}").build();
    LLD_CHECK_EQ(a.to_text(), b.to_text());
}

// Four rules broken at once: no http(s) scheme, a body on a GET, a zero
// timeout, and 11 retries. One message lists all four, in the order in
// which build() checks them.
LLD_TEST(build_reports_every_problem_at_once) {
    RequestBuilder builder{Method::get, "ftp://files.example.com"};
    builder.json("{}").timeout(0ms).retries(11);
    LLD_CHECK_EQ(problems_of(builder),
                 std::string{"cannot build the request: the URL must start with http:// or "
                             "https://; a GET request cannot have a body; the timeout must be "
                             "positive; retries must be between 0 and 10"});
}

// One rule per check: each builder breaks exactly one rule, and the check
// looks for that rule's words in the message. The URL rules come first;
// the "\r\n" case is a header-injection attempt through the URL. The last
// check is the counterpart of the POST rule: a PUT may be retried.
LLD_TEST(build_checks_each_part_and_each_combination) {
    LLD_CHECK(mentions(problems_of(RequestBuilder{Method::get, "https:///search"}), "no host"));
    LLD_CHECK(mentions(problems_of(RequestBuilder{Method::get, "https://a.example\r\nX-Admin: yes"}),
                       "must not contain spaces, control characters"));
    LLD_CHECK(mentions(problems_of(RequestBuilder{Method::get, "https://a.example/s#top"}), "'#'"));
    LLD_CHECK(mentions(problems_of(RequestBuilder{Method::get, "https://user:pw@a.example/"}),
                       "user name or password"));
    LLD_CHECK(mentions(problems_of(RequestBuilder{Method::put, orders}.header("Content-Length", "1")),
                       "Content-Length is set by build()"));
    LLD_CHECK(mentions(problems_of(RequestBuilder{Method::put, orders}.body("text/plain\nX: 1", "a")),
                       "content type on one line"));
    LLD_CHECK(mentions(problems_of(RequestBuilder{Method::get, orders}.retries(-1)),
                       "between 0 and 10"));
    LLD_CHECK(mentions(problems_of(RequestBuilder{Method::get, orders}.header("Host", "x")),
                       "Host is set by build()"));
    LLD_CHECK(mentions(problems_of(RequestBuilder{Method::put, orders}.header("content-type", "x")),
                       "set Content-Type with body() or json()"));
    LLD_CHECK(mentions(problems_of(RequestBuilder{Method::get, orders}.header("X Y", "1")),
                       "not a valid header name"));
    LLD_CHECK(mentions(problems_of(RequestBuilder{Method::get, orders}.header("X-A", "1\nX-B: 2")),
                       "line break"));
    LLD_CHECK(mentions(problems_of(RequestBuilder{Method::put, orders}.body("", "data")),
                       "content type"));
    LLD_CHECK(mentions(problems_of(RequestBuilder{Method::get, orders}.query("", "1")),
                       "query parameter needs a name"));
    LLD_CHECK(mentions(problems_of(RequestBuilder{Method::post, orders}.retries(1)),
                       "POST request is not idempotent"));
    LLD_CHECK_EQ(problems_of(RequestBuilder{Method::put, orders}.retries(1)), std::string{"built"});
}

// build() is const, so the throw changes nothing: the same builder, with
// the timeout step called again with a valid value, then builds.
LLD_TEST(a_failed_build_leaves_the_builder_ready_to_fix) {
    RequestBuilder builder{Method::get, orders};
    builder.timeout(0ms);
    LLD_CHECK_THROWS(builder.build(), std::invalid_argument);
    builder.timeout(1s);
    LLD_CHECK(builder.build().timeout() == 1000ms);
}

// The URL has a query but no path, so build() puts "/" in front of it.
LLD_TEST(a_url_without_a_path_gets_the_root_path) {
    const HttpRequest request = RequestBuilder{Method::get, "https://a.example?x=1"}.build();
    LLD_CHECK_EQ(request.host(), std::string{"a.example"});
    LLD_CHECK_EQ(request.target(), std::string{"/?x=1"});
}

// The URL already has "?page=2", so the new parameter is joined with '&'.
// In its value, each space becomes %20 and '&' becomes %26 (their codes in
// hexadecimal), so the '&' cannot be mistaken for a new parameter. A URL
// with no path and no query gets the target "/".
LLD_TEST(query_values_are_percent_encoded) {
    const HttpRequest request = RequestBuilder{Method::get, "https://shop.example.com/search?page=2"}
                                    .query("q", "blue shoes & socks")
                                    .build();
    LLD_CHECK_EQ(request.target(), std::string{"/search?page=2&q=blue%20shoes%20%26%20socks"});
    const HttpRequest root = RequestBuilder{Method::get, "https://example.com"}.build();
    LLD_CHECK_EQ(root.target(), std::string{"/"});
}

// RequestBuilder{authorized} makes a temporary copy of the set-up builder;
// the query step changes only that copy, and build() ends the statement.
// So `authorized` itself never gains a query parameter.
LLD_TEST(one_builder_can_serve_as_a_template_for_several_requests) {
    RequestBuilder authorized{Method::get, orders};
    authorized.bearer_token("t0k3n").timeout(2s);
    const HttpRequest first = RequestBuilder{authorized}.query("page", "1").build();
    const HttpRequest second = RequestBuilder{authorized}.query("page", "2").build();
    LLD_CHECK_EQ(first.target(), std::string{"/v1/orders?page=1"});
    LLD_CHECK_EQ(second.target(), std::string{"/v1/orders?page=2"});
    const HttpRequest plain = authorized.build();
    LLD_CHECK_EQ(plain.target(), std::string{"/v1/orders"});  // the template is unchanged
}

// get with no options uses every default (30 s, redirects followed); with
// a designated initializer, only the named options change. A URL with no
// scheme throws, because get builds through RequestBuilder::build().
LLD_TEST(get_takes_named_options_with_defaults) {
    const HttpRequest plain = get("https://example.com/status");
    LLD_CHECK(plain.timeout() == 30s);
    LLD_CHECK(plain.follows_redirects());
    const HttpRequest quick = get("https://example.com/status", {.timeout = 2s, .max_retries = 1});
    LLD_CHECK(quick.timeout() == 2s);
    LLD_CHECK_EQ(quick.max_retries(), 1);
    LLD_CHECK_THROWS(get("example.com/status"), std::invalid_argument);
}
// [/snippet:tests]
