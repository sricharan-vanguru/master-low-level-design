#pragma once

#include <string_view>

#include "notifier.hpp"

namespace app {

// [snippet:silent]
// A driven adapter that drops every message: a null object for runs
// where nobody should be told anything, such as a rehearsal.
// `final`: nothing derives from it. It has no members, so it owns nothing
// and needs no constructor.
class SilentNotifier final : public core::Notifier {
public:
    // The parameters have no names because they are never used, which also
    // keeps the compiler from warning about unused parameters. The empty
    // body {} is the whole behaviour: the message is accepted and dropped.
    void notify(const domain::StudentId&, std::string_view) override {}
};
// [/snippet:silent]

}  // namespace app
