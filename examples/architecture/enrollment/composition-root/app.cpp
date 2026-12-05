#include "app.hpp"

#include "notifier_factory.hpp"

namespace app {

// [snippet:app-ctor]
// Members are initialized in declaration order, whatever order this
// list is written in; the list follows it so that it reads truthfully.
// The full order is: courses_ and students_ (not in the list, so they are
// default-constructed, as empty stores), then notifier_, service_, and
// console_. If make_notifier threw, the two stores already built would be
// destroyed and no App would exist.
App::App(const Config& config, std::ostream& out)
    // make_notifier returns a std::unique_ptr, and notifier_ takes
    // ownership of the new notifier object from it.
    : notifier_{make_notifier(config.notifier, out)},
      // *notifier_ is the notifier object itself (the unique_ptr is
      // dereferenced). The service keeps its address and the address of
      // each store; it owns none of them.
      service_{courses_, students_, *notifier_},
      // The console keeps the address of service_, seen as the driving
      // port type, core::EnrollmentUseCases.
      console_{service_} {}
// [/snippet:app-ctor]

}  // namespace app
