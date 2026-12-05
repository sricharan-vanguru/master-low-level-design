// MOD-07 example, first iteration: one class per noun in the problem
// statement. Compiled to show that it is valid C++, but not used: the page
// explains what is wrong with it, and second_iteration.hpp replaces it.
//
// Ownership: unclear, which is one of its problems. Theatre owns events by
// value; everything else points at everything else without owning it.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace lld::concepts::first {

// [snippet:first]
// FLAWED on purpose: one class for every noun in the problem statement.
// These three lines are forward declarations: they tell the compiler "a
// class with this name exists, defined later", so the classes below can
// hold pointers to it before its full definition appears.
class Customer;
class Event;
class Seat;

// A class wrapping one number with no rules of its own.

class Price {
public:
    std::int64_t cents = 0;
};

// A ticket points at its event, its seat, and its buyer. A raw pointer
// (`T*`) here means "knows about, does not own": the ticket never deletes
// what it points at, and nothing guarantees the object is still alive.
// `= nullptr` starts each pointer as "points at nothing".
class Ticket {
public:
    Event* event = nullptr;
    Seat* seat = nullptr;
    Customer* customer = nullptr;
};

// One object per seat, although the seats are all the same: the only useful
// fact is how many are taken. `ticket` points back at the Ticket that points
// at this seat, so every sale and refund must update both sides.
class Seat {
public:
    bool taken = false;
    Ticket* ticket = nullptr;
};

class Customer {
public:
    std::string name;
    // A second back link: pointers to this customer's tickets.
    std::vector<Ticket*> tickets;  // must agree with each Ticket::customer
};

class Event {
public:
    std::string title;
    int starts_at_hour = 0;
    Price price;
    std::vector<Seat> seats;  // 300 seats that are all the same
};

// Refund and SalesSummary are results of an operation, not things the
// theatre keeps; here they are classes because the words appeared.
class Refund {
public:
    Ticket* ticket = nullptr;
    Price amount;
};

class SalesSummary {
public:
    Event* event = nullptr;
    int sold = 0;
    Price revenue;
};

class Theatre {
public:
    // A std::vector keeps its elements side by side. When it runs out of
    // room, push_back moves every element to a new block of memory, so a
    // Ticket::event pointer into it would point at freed memory (dangle).
    std::vector<Event> events;  // adding one may move all the others
};

// Where every rule ends up, reaching through pointers into every other
// class. Its three operations are only declared, never defined: their
// bodies are never written.
class BoxOffice {
public:
    // Stores the theatre's address (`&theatre`); the box office does not own
    // it, so the theatre must outlive the box office.
    explicit BoxOffice(Theatre& theatre) : theatre_(&theatre) {}
    bool sell(Event& event, Customer& customer, int quantity, int now_hour);
    Refund refund(Ticket& ticket, int now_hour);
    SalesSummary summarise(Event& event);

private:
    Theatre* theatre_;
    // The same vector problem: the next sale may reallocate this, and every
    // Seat::ticket and Customer::tickets pointer then dangles.
    std::vector<Ticket> tickets_;  // Seat::ticket and Customer::tickets point in here
};
// [/snippet:first]

}  // namespace lld::concepts::first
