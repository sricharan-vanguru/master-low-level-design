// CPP-02 exercise: predict the output before running it.
#include "tracer.hpp"

#include <string>

using lld::lifetime::Tracer;

// [snippet:exercise]
// A struct with two Tracer members. `Tracer lamp{"lamp"};` is a default
// member initializer: every Desk builds its lamp from "lamp", and its
// chair from "chair", without Desk having to write a constructor.
struct Desk {
    Tracer lamp{"lamp"};
    Tracer chair{"chair"};
};

int main() {
    Tracer a("a");
    Desk desk;
    // The loop body runs twice, with i = 1 and then i = 2.
    // std::to_string(i) turns the number into text, so the names are
    // "step 1" and "step 2".
    for (int i = 1; i <= 2; ++i) {
        Tracer step("step " + std::to_string(i));
    }
    Tracer("note");
    Tracer b("b");
}
// [/snippet:exercise]
