#include "before.hpp"

#include <chrono>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace before {

DueTomorrow::DueTomorrow(std::shared_ptr<ReminderContext> context)
    : context_{std::move(context)} {}

std::vector<Loan> DueTomorrow::select(const std::vector<Loan>& loans) const {
    std::vector<Loan> due;
    for (const Loan& loan : loans) {
        if (loan.due == context_->today + std::chrono::days{1}) {
            due.push_back(loan);
        }
    }
    return due;
}

ReminderBuilder& ReminderBuilder::to(std::string email) {
    to_ = std::move(email);
    return *this;
}

ReminderBuilder& ReminderBuilder::title(std::string title) {
    title_ = std::move(title);
    return *this;
}

ReminderBuilder& ReminderBuilder::due(Date due) {
    due_ = due;
    return *this;
}

Reminder ReminderBuilder::build() const {
    return {to_, "'" + title_ + "' is due back on " + to_text(due_)};
}

std::unique_ptr<ReminderBuilder> ReminderFactory::create_builder() {
    return std::make_unique<ReminderBuilder>();
}

MailListener::MailListener(MailSender& sender, std::shared_ptr<ReminderContext> context)
    : sender_{&sender}, context_{std::move(context)} {}

void MailListener::on_reminder(const Reminder& reminder) {
    sender_->send(reminder);
    ++context_->sent;
}

ReminderService& ReminderService::instance() {
    static ReminderService service;
    return service;
}

void ReminderService::configure(std::shared_ptr<ReminderContext> context,
                                std::unique_ptr<SelectionStrategy> strategy) {
    context_ = std::move(context);
    strategy_ = std::move(strategy);
}

void ReminderService::subscribe(ReminderListener& listener) {
    listeners_.push_back(&listener);
}

// [snippet:run]
// Sends a reminder for every loan the strategy selects, by way of every
// subscribed listener. Each step goes through a pattern, and the real
// work (pick the loans due tomorrow, make the text, send it, count it)
// is spread over four classes and a shared context.
int ReminderService::run(const std::vector<Loan>& loans) {
    // A singleton can be used before it is set up, so run has to check at
    // run time what a constructor parameter would have guaranteed.
    if (!context_ || !strategy_) {
        throw std::logic_error{"ReminderService::run before configure"};
    }
    // select returns a new vector of the chosen loans. The range-for keeps
    // that temporary vector alive until the loop ends.
    for (const Loan& loan : strategy_->select(loans)) {
        // A fresh heap-allocated builder for each reminder, from the factory.
        const auto builder = ReminderFactory::create_builder();
        // Each setter returns the builder itself, so the calls chain.
        const Reminder reminder = builder->to(loan.member_email).title(loan.title).due(loan.due).build();
        // Calls every stored pointer. If a listener was subscribed twice it
        // is called twice; if it has been destroyed, this call is
        // undefined behaviour.
        for (ReminderListener* listener : listeners_) {
            listener->on_reminder(reminder);
        }
    }
    // Not "how many this run sent": the listener has been adding to this
    // shared total on every run since the context was created.
    return context_->sent;
}
// [/snippet:run]

void ReminderService::reset() {
    context_.reset();
    strategy_.reset();
    listeners_.clear();
}

}  // namespace before
