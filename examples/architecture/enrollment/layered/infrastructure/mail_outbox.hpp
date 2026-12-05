#pragma once

#include <ostream>
#include <string_view>

#include "course.hpp"

namespace infrastructure {

// [snippet:outbox]
// Sends notifications; it stands in for an email gateway and writes
// each message as one line.
class MailOutbox {
public:
    // `out` must outlive the outbox. The constructor takes a reference (so
    // a null stream cannot be passed) and stores its address, &out.
    explicit MailOutbox(std::ostream& out) : out_{&out} {}

    // Writes "notify <id>: <text>" and a newline to the stream. It returns
    // nothing and does not check the stream for errors; a real email
    // gateway could fail or be slow, and the service would then have to decide what to do.
    void send(const domain::StudentId& to, std::string_view text);

private:
    std::ostream* out_;  // non-owning, never null; a pointer keeps the class assignable
};
// [/snippet:outbox]

}  // namespace infrastructure
