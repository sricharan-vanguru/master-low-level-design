#pragma once

#include <map>
#include <optional>
#include <string>

#include "handler.hpp"

// [snippet:handlers]
// The four levels. Each one derives from Handler and overrides only
// try_handle, its own "is this mine?" rule; none of them knows which
// handlers come before or after it. `final` says no class may derive from
// these in turn. Each try_handle is private: only Handler::handle calls
// it, through the base class.

// Answers known questions with a help article.
// Takes a ticket whose topic is in its map and that asks for no refund.
class FaqBot final : public Handler {
public:
    // The map is taken by value and moved into the bot, so the bot keeps
    // its own copy of the articles. `explicit` stops a map from turning
    // into a FaqBot by accident.
    explicit FaqBot(std::map<std::string, std::string> articles);  // topic -> article

private:
    std::optional<Resolution> try_handle(const Ticket& ticket) const override;
    std::map<std::string, std::string> articles_;
};

// Answers billing tickets, refunding up to a limit.
// Takes any billing ticket with refund_cents <= its limit; a refund of 0
// is a plain question, which it answers.
class BillingAgent final : public Handler {
public:
    explicit BillingAgent(int refund_limit_cents);  // throws if negative

private:
    std::optional<Resolution> try_handle(const Ticket& ticket) const override;
    int refund_limit_cents_;
};

// Takes technical tickets that are not critical.
// No settings, so no constructor is written: the compiler's default one is
// public, which is why a test can write `Engineer engineer;`.
class Engineer final : public Handler {
private:
    std::optional<Resolution> try_handle(const Ticket& ticket) const override;
};

// Approves larger refunds, up to a higher limit, and takes critical tickets.
// It takes any billing refund from 1 cent up to its limit; the refunds it
// sees are "larger" only because, in the standard chain, the billing agent
// before it has already taken the small ones. It does not answer billing
// questions with no refund.
class Manager final : public Handler {
public:
    explicit Manager(int refund_limit_cents);  // throws if negative

private:
    std::optional<Resolution> try_handle(const Ticket& ticket) const override;
    int refund_limit_cents_;
};
// [/snippet:handlers]
