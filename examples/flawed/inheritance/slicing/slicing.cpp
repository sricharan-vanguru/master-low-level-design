// CPP-10 flawed example: storing objects of a polymorphic class by value.
// Each derived object is sliced down to its base when copied into the
// vector, so the overrides never run. Defined behaviour, but wrong.
// Compiled only.
//
// Ownership: the vector owns copies of the base part only.
// Thread safety: none.
#include <iostream>
#include <string>
#include <vector>

namespace {

// [snippet:slicing]
// A small polymorphic class: text() is virtual, so DueSoon can replace it.
// Nothing stops it being copied by value, which is the problem below.
class Reminder {
public:
    virtual ~Reminder() = default;
    [[nodiscard]] virtual std::string text() const { return "Library reminder"; }
};

class DueSoon : public Reminder {
public:
    [[nodiscard]] std::string text() const override { return "Your loan is due soon"; }
};

void send_all() {
    // Each element is a whole Reminder object, exactly sizeof(Reminder)
    // bytes. There is no room in it for anything a derived class adds.
    std::vector<Reminder> queue;      // stores Reminder values
    // DueSoon{} is a temporary DueSoon. push_back accepts it because a
    // DueSoon is a Reminder, then builds a new Reminder from the Reminder
    // part only (this is slicing). The new element is a plain Reminder, so
    // its virtual calls run Reminder's versions. The temporary is then
    // destroyed; nothing of the DueSoon survives.
    queue.push_back(DueSoon{});       // copies only the Reminder part
    for (const Reminder& reminder : queue) {
        // A virtual call, but the object really is a Reminder now, so the
        // DueSoon override never runs.
        std::cout << reminder.text() << '\n';  // prints "Library reminder"
    }
}
// [/snippet:slicing]

}  // namespace

int main() { send_all(); }
