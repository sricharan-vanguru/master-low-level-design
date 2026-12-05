// CPP-02 example: objects that announce their own construction and
// destruction, so the order is visible in the program's output.
//
// Ownership: Tracer owns its name by value; Session owns two Tracers as
// members. Thread safety: none; output goes to std::cout.
#pragma once

#include <iostream>
#include <string>
#include <utility>

namespace lld::lifetime {

// [snippet:tracer]
// A class that does nothing but announce itself: one line of output when
// an object is created, one when it is destroyed. Give each object a name,
// and the program's output becomes a record of exactly when each lifetime
// starts and ends.
class Tracer {
public:
    // The constructor. `name` is the constructor's own string (by value), so
    // std::move hands its characters over to name_ instead of copying them
    // again. The body runs after name_ exists, so it can print it.
    explicit Tracer(std::string name) : name_(std::move(name)) {
        std::cout << "  construct " << name_ << '\n';
    }
    // The destructor: same name as the class with a `~` in front, no
    // parameters, no return type. Nobody calls it by hand; C++ calls it
    // automatically when the object's lifetime ends. name_ is destroyed
    // just after this body finishes, so the body can still print it.
    ~Tracer() { std::cout << "  destroy " << name_ << '\n'; }

private:
    std::string name_;
};
// [/snippet:tracer]

// [snippet:session]
// Members are constructed in the order they are declared, and destroyed in
// the reverse order, whatever order the initializer list is written in.
class Session {
public:
    Session() : log_("session.log"), cache_("session.cache") {
        std::cout << "  session body runs\n";
    }
    ~Session() { std::cout << "  session destructor body runs\n"; }

private:
    Tracer log_;
    Tracer cache_;
};
// [/snippet:session]

}  // namespace lld::lifetime
