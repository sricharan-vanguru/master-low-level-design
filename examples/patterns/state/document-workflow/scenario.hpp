#pragma once

#include <stdexcept>
#include <string>
#include <vector>

// [snippet:scenario]
// One review story, run against any of the three Document designs. Each
// line is the event and then the document's version and status, or why
// the event was refused.
// `template <class Doc>`: Doc is a placeholder for a type, filled in by the
// caller, as in review_story<Document>(). The code only needs Doc to have
// these member functions; the three designs share no base class.
template <class Doc>
std::vector<std::string> review_story() {
    Doc doc{"Onboarding guide", "Ana", "Welcome to the team."};  // Ana is the author
    std::vector<std::string> log;
    // A helper lambda that runs one event and logs the result. [&] lets it
    // use `doc` and `log` by reference. `auto action` makes it a generic
    // lambda: each call can pass a different little lambda as the action.
    auto step = [&](const std::string& event, auto action) {
        try {
            action();  // run the event; if it throws, skip straight to catch
            log.push_back(event + ": v" + std::to_string(doc.version()) + " " + doc.describe());
        // std::invalid_argument is a kind of std::logic_error, so this also
        // catches "Ben already approved" and "authors cannot approve ...".
        // Any other exception is not caught here.
        } catch (const std::logic_error& refused) {
            log.push_back(event + ": refused: " + refused.what());
        }
    };
    // Each action is a lambda; [&] lets it call doc. "start" does nothing,
    // so its line just shows the starting state.
    step("start", [] {});
    step("submit", [&] { doc.submit(); });
    step("approve by Ben", [&] { doc.approve("Ben"); });
    step("reject by Chen", [&] { doc.reject("Chen", "add the Wi-Fi steps"); });
    step("approve by Ben", [&] { doc.approve("Ben"); });  // refused: it is a draft now
    step("edit", [&] { doc.edit("Welcome to the team. Wi-Fi: ask the front desk."); });
    step("submit", [&] { doc.submit(); });                    // a new review
    step("approve by Ben", [&] { doc.approve("Ben"); });      // must count again
    step("approve by Chen", [&] { doc.approve("Chen"); });    // second approval: published
    step("edit", [&] { doc.edit("Welcome!"); });
    step("revise", [&] { doc.revise(); });
    step("archive", [&] { doc.archive(); });
    step("submit", [&] { doc.submit(); });  // refused: archived allows nothing
    return log;
}
// [/snippet:scenario]
