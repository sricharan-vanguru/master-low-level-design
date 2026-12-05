#pragma once

#include <memory>
#include <ostream>

#include "config.hpp"
#include "notifier.hpp"

namespace app {

// [snippet:factory]
// Chooses the notifier at run time. The caller owns the result, which
// is never null. `out` must outlive it.
// The return type is a std::unique_ptr to the port, core::Notifier, so
// the caller gets an owned object without learning its class. Only the
// stream notifier uses `out`; the silent one ignores it. Throws
// std::invalid_argument for a choice it does not know.
std::unique_ptr<core::Notifier> make_notifier(NotifierChoice choice, std::ostream& out);
// [/snippet:factory]

}  // namespace app
