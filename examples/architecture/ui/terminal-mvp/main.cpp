#include <iostream>
#include <sstream>
#include <string>
#include <string_view>

#include "mvc.hpp"
#include "mvp.hpp"
#include "mvvm.hpp"

namespace {

// [snippet:script]
// What the user types, the same for all three versions.
// An array of pointers to fixed text (string literals), sized by the
// compiler from the list: eight lines. It tries a seat, a second seat, a
// waitlist place, a repeat, a bad id (lower-case s), a drop that promotes,
// a drop of someone absent, and an unknown command.
constexpr const char* script[] = {
    "enroll S1", "enroll S2", "enroll S3", "enroll S2", "enroll s9", "drop S1", "drop S7", "list",
};

// A fresh two-seat course for each run. parse returns an optional; `*`
// takes the code out without a check, which is safe only because "CS101"
// is known to be a valid code.
domain::Course software_design() {
    return domain::Course{*domain::CourseCode::parse("CS101"), "Software Design", 2};
}

// Echoes each line, as a terminal would, and hands it to the screen.
// A template, so `typed` can be any callable taking a line: each run_
// function below passes a lambda that forwards to its own version's
// input handler. The loop converts each `const char*` to a
// std::string_view, a view of the same text with no copy.
template <typename Typed>
void type_script(std::ostream& out, Typed typed) {
    for (const std::string_view line : script) {
        out << "> " << line << '\n';
        typed(line);
    }
}
// [/snippet:script]

// [snippet:wiring]
// Each function builds one version over its own roster, types the script,
// and returns everything printed. All output goes to a std::ostringstream
// (a stream that collects text in memory) so the three can be compared.
// The declaration order is the ownership story: the roster and the stream
// first, the objects that point at them after. Locals are destroyed in
// reverse order, so the screen objects go (and disconnect) before the
// roster they watch. The lambdas capture by reference ([&]), which is
// safe because type_script finishes before any local is destroyed.
std::string run_mvc() {
    model::Roster roster{software_design()};
    std::ostringstream out;
    mvc::RosterView view{roster, out};
    mvc::RosterController controller{roster, view};
    view.render();  // the first paint: the view only redraws on a change
    type_script(out, [&](std::string_view line) { controller.handle(line); });
    return out.str();
}

std::string run_mvp() {
    model::Roster roster{software_design()};
    std::ostringstream out;
    mvp::TerminalRosterView view{out};
    mvp::RosterPresenter presenter{roster, view};  // needs the view, so built after it
    view.attach(presenter);  // now the view can report input to the presenter
    presenter.start();       // subscribe, then the first paint
    type_script(out, [&](std::string_view line) { view.typed(line); });
    return out.str();
}

std::string run_mvvm() {
    model::Roster roster{software_design()};
    std::ostringstream out;
    mvvm::RosterViewModel view_model{roster};
    mvvm::TerminalRosterView view{view_model, out};  // binds and paints at once
    type_script(out, [&](std::string_view line) { view.typed(line); });
    return out.str();
}
// [/snippet:wiring]

}  // namespace

// [snippet:main]
// Prints the MVP run, then checks that the other two printed exactly the
// same text, character for character. `?:` picks "yes" or "no".
int main() {
    const std::string mvp = run_mvp();
    std::cout << mvp;
    std::cout << "MVC prints the same: " << (run_mvc() == mvp ? "yes" : "no") << '\n';
    std::cout << "MVVM prints the same: " << (run_mvvm() == mvp ? "yes" : "no") << '\n';
}
// [/snippet:main]
