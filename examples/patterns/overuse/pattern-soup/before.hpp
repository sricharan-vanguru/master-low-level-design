#pragma once

#include <memory>
#include <string>
#include <vector>

#include "loans.hpp"

// Every pattern below is written correctly. None of them is needed.
namespace before {

// [snippet:context]
// Shared by every object below, and changed by some of them.
// Each holder keeps a std::shared_ptr to the same ReminderContext, so a
// change made through one holder is seen by all the others. `today` is
// read by the strategy to decide what is due; `sent` is a running total
// that the listener adds to on every reminder, across every run.
struct ReminderContext {
    Date today;
    int sent = 0;
};
// [/snippet:context]

// [snippet:soup]
// Strategy, with one strategy.
// An interface for "which loans get a reminder". It hurts because there is
// only one rule, so the interface and the virtual call buy nothing; a plain
// function would do.
class SelectionStrategy {
public:
    virtual ~SelectionStrategy() = default;
    // Returns copies of the loans it selects.
    virtual std::vector<Loan> select(const std::vector<Loan>& loans) const = 0;
};

// The only strategy: loans due the day after context->today. It does not
// take today's date as an argument; it reads it from the shared context,
// so anyone else holding the context can change what select returns.
class DueTomorrow final : public SelectionStrategy {
public:
    explicit DueTomorrow(std::shared_ptr<ReminderContext> context);
    // `const` promises not to change the strategy, but the context it
    // points at is not const and can change at any time.
    std::vector<Loan> select(const std::vector<Loan>& loans) const override;

private:
    std::shared_ptr<ReminderContext> context_;  // one of four holders
};

// Builder, for a struct of two strings.
// Each setter stores one value and returns *this, so calls can be chained:
// builder.to(...).title(...).due(...).build(). A Reminder has just two
// fields, both always needed, so a brace initializer would build it in
// one line; the builder adds a class and a place to forget a field.
class ReminderBuilder final {
public:
    ReminderBuilder& to(std::string email);
    ReminderBuilder& title(std::string title);
    ReminderBuilder& due(Date due);
    // Makes the Reminder: the email, and the text "'title' is due back on
    // YYYY-MM-DD".
    Reminder build() const;

private:
    std::string to_;
    std::string title_;
    Date due_{};
};

// Factory, for the one builder.
// create_builder only calls std::make_unique<ReminderBuilder>(). There is
// one kind of builder, so the factory hides no choice, and it puts each
// builder on the heap for no reason.
class ReminderFactory final {
public:
    static std::unique_ptr<ReminderBuilder> create_builder();
};

// Observer, with one observer.
// Lets any number of listeners hear about each reminder. There is only one
// listener, fixed when the program starts, so the subscribe list adds
// lifetime problems (below) without adding a choice.
class ReminderListener {
public:
    virtual ~ReminderListener() = default;
    virtual void on_reminder(const Reminder& reminder) = 0;
};

// The only listener: sends the reminder through the MailSender, then adds
// 1 to context->sent. The count is a side effect hidden inside a listener,
// so run's return value depends on every earlier run that shared the
// same context.
class MailListener final : public ReminderListener {
public:
    MailListener(MailSender& sender, std::shared_ptr<ReminderContext> context);
    void on_reminder(const Reminder& reminder) override;  // sends, then counts

private:
    MailSender* sender_;  // borrowed: the sender must outlive this listener
    std::shared_ptr<ReminderContext> context_;
};

// Singleton, for an object that one function would replace.
// The constructor is private and copying is deleted, so the only
// ReminderService is the one instance() returns. It lives until the
// program ends, so whatever one caller or test leaves in it (a context,
// a strategy, listener pointers), the next caller finds.
class ReminderService final {
public:
    // Returns a reference to the one service, created on the first call.
    static ReminderService& instance();
    ReminderService(const ReminderService&) = delete;
    ReminderService& operator=(const ReminderService&) = delete;

    // Must be called before run. Takes a share of the context, and takes
    // ownership of the strategy (std::unique_ptr, moved in).
    void configure(std::shared_ptr<ReminderContext> context,
                   std::unique_ptr<SelectionStrategy> strategy);
    // Stores the listener's address. Nothing stops the same listener being
    // added twice, and nothing removes it when the listener is destroyed.
    void subscribe(ReminderListener& listener);  // keeps a pointer; never forgets it
    // Throws std::logic_error unless configure has run since the last reset.
    // Returns the running total in the shared context, not this run's count.
    int run(const std::vector<Loan>& loans);     // returns context->sent
    void reset();                                // for tests: forget everything

private:
    ReminderService() = default;  // private: only instance() can create one
    std::shared_ptr<ReminderContext> context_;
    std::unique_ptr<SelectionStrategy> strategy_;
    // Raw pointers to listeners the service does not own. Each one dangles
    // as soon as its listener is destroyed, unless reset() runs first.
    std::vector<ReminderListener*> listeners_;
};
// [/snippet:soup]

}  // namespace before
