#pragma once

#include <chrono>
#include <iosfwd>
#include <string>
#include <vector>

using Date = std::chrono::sys_days;

std::string to_text(Date date);  // "2026-11-19"

struct Loan {
    std::string member_email;
    std::string title;
    Date due;
};

struct Reminder {
    std::string to;
    std::string text;

    bool operator==(const Reminder&) const = default;
};

// [snippet:sender]
// The mail service is outside the program, so it stays behind an
// interface: the real one sends mail, and tests use a fake.
// One pure virtual function: each kind of sender supplies its own send.
// The code that sends reminders takes a MailSender& and never knows
// whether it is talking to the real service or to a test's fake.
class MailSender {
public:
    // Virtual, so a sender deleted through a MailSender pointer is
    // destroyed correctly.
    virtual ~MailSender() = default;
    virtual void send(const Reminder& reminder) = 0;

protected:
    // Protected: a derived class can be built and copied, but code cannot
    // assign one MailSender& to another, which would copy only the base
    // part (slicing).
    MailSender() = default;
    MailSender(const MailSender&) = default;
    MailSender& operator=(const MailSender&) = default;
};
// [/snippet:sender]

// Stands in for a real mail service: writes each message to a stream.
class PrintingSender final : public MailSender {
public:
    explicit PrintingSender(std::ostream& out) : out_{&out} {}
    void send(const Reminder& reminder) override;

private:
    std::ostream* out_;  // not owned; must outlive the sender
};

// For tests: keeps every message it is given.
class RecordingSender final : public MailSender {
public:
    void send(const Reminder& reminder) override { sent.push_back(reminder); }
    std::vector<Reminder> sent;
};
