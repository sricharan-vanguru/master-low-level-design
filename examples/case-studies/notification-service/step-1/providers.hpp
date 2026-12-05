#pragma once

// Stand-ins for three providers' client libraries. Each has its own
// shape, as real ones do: one returns a status code, one throws, one
// returns an enum. These fakes deliver nothing. They record what they
// were given and can be told to fail, so that the tests and the demo are
// exact. None of them is safe to use from two threads at once.

#include <deque>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// [snippet:providers]
namespace acme_mail {

struct Envelope {
    std::string from;
    std::string to;
    std::string subject;
    std::string text;
    std::string dedupe_key;  // a repeated key is accepted and not sent again
};

// Returns an HTTP-style status: 202 accepted, 400 bad request,
// 429 too many requests, 503 unavailable, 504 timed out.
class Client {
public:
    [[nodiscard]] int submit(const Envelope& envelope);

    // For tests: the next submit returns status. If delivered_anyway, the
    // message is delivered even so, as when a reply is lost on the way back.
    void fail_next(int status, bool delivered_anyway = false);
    [[nodiscard]] const std::vector<Envelope>& delivered() const noexcept { return delivered_; }

private:
    struct Failure {
        int status;
        bool delivered_anyway;
    };
    void deliver(const Envelope& envelope);

    std::deque<Failure> failures_;
    std::vector<Envelope> delivered_;
    std::set<std::string> seen_keys_;
};

}  // namespace acme_mail

namespace textly {

class Error : public std::runtime_error {
public:
    Error(const std::string& what, bool retryable) : std::runtime_error(what), retryable_(retryable) {}
    [[nodiscard]] bool retryable() const noexcept { return retryable_; }

private:
    bool retryable_;
};

struct Text {
    std::string number;
    std::string body;
};

// Throws textly::Error when the text was not accepted. No deduplication.
class Gateway {
public:
    void send_text(const std::string& number, const std::string& body);

    void fail_next(const std::string& what, bool retryable, bool delivered_anyway = false);
    [[nodiscard]] const std::vector<Text>& delivered() const noexcept { return delivered_; }

private:
    struct Failure {
        std::string what;
        bool retryable;
        bool delivered_anyway;
    };
    std::deque<Failure> failures_;
    std::vector<Text> delivered_;
};

}  // namespace textly

namespace pushy {

enum class Result { ok, unregistered_device, unavailable };

struct Push {
    std::string device;
    std::string title;
    std::string body;
};

class Api {
public:
    [[nodiscard]] Result push(std::string_view device, std::string_view title, std::string_view body);

    void fail_next(Result result);
    [[nodiscard]] const std::vector<Push>& delivered() const noexcept { return delivered_; }

private:
    std::deque<Result> failures_;
    std::vector<Push> delivered_;
};

}  // namespace pushy
// [/snippet:providers]
