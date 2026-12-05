#pragma once

#include <memory>
#include <ostream>
#include <string>
#include <string_view>

#include "config.hpp"
#include "console.hpp"
#include "enrollment_service.hpp"
#include "memory_courses.hpp"
#include "memory_students.hpp"
#include "notifier.hpp"

namespace app {

// [snippet:app]
// The object graph of one run of the program, owned in one place.
// Members are declared in the order they must be built: everything a
// member refers to is declared above it. C++ destroys members in the
// reverse order, so nothing is destroyed while something still refers
// to it.
class App {
public:
    // `out` receives notifications and must outlive the App. `config` is
    // only read while the constructor runs (to choose the notifier), so it
    // may be destroyed afterwards. Building an App builds the whole graph.
    App(const Config& config, std::ostream& out);

    // The members point at each other. The unique_ptr already blocks
    // copying; these lines also suppress the implicit move, which would
    // compile and leave the new App's service pointing at the old App's
    // stores.
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    // Runs one console command and returns the reply. The App adds nothing
    // of its own: it forwards the line to the console, the driving adapter.
    std::string run(std::string_view line) { return console_.run(line); }

private:
    // The App owns all five parts by value, except the notifier, which it
    // owns through a std::unique_ptr because its class is chosen at run
    // time (a StreamNotifier or a SilentNotifier). The two stores are the
    // driven adapters for storage; nothing else owns them.
    adapters::MemoryCourses courses_;
    adapters::MemoryStudents students_;
    // A unique_ptr to the port type, core::Notifier: the App knows it owns
    // "some notifier", and deleting it through the base class is safe
    // because Notifier has a virtual destructor.
    std::unique_ptr<core::Notifier> notifier_;  // owned, never null; chosen at run time
    core::EnrollmentService service_;           // refers to the three above
    adapters::Console console_;                 // refers to service_
};
// [/snippet:app]

}  // namespace app
