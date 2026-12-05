#pragma once

#include "reminders.hpp"

#include <utility>
#include <vector>

namespace clinic {

// [snippet:memory-book]
// A complete appointment book kept in memory. Tests use it as a fake:
// it really answers queries, just without a database. The demo uses it
// too, which is common for fakes that are this simple.
// `final`: nothing derives from it. `public AppointmentBook`: it is an AppointmentBook, so
// the service can be given one wherever it expects a book.
class MemoryBook final : public AppointmentBook {
public:
    // Adds an appointment at the end. The parameter is a copy the function owns, so it is
    // moved into the vector rather than copied a second time.
    void book(Appointment appointment) { appointments_.push_back(std::move(appointment)); }

    // The same promise as the port: copies of the appointments with from <= start < to,
    // in booking order. A plain scan of every appointment, fine for a handful in a test.
    // `override` asks the compiler to check that this really replaces the port's function.
    [[nodiscard]] std::vector<Appointment> between(Minutes from, Minutes to) const override {
        std::vector<Appointment> out;
        for (const Appointment& a : appointments_) {
            if (from <= a.start && a.start < to) out.push_back(a);  // in the window: copy it
        }
        return out;
    }

private:
    std::vector<Appointment> appointments_;  // in the order they were booked
};
// [/snippet:memory-book]

}  // namespace clinic
