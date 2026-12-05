// FLAWED EXAMPLE (PAT-19): a subject that stores raw listener pointers.
// Compiled to show that it builds without warnings; not run as a test.
//
// Ownership: main owns the feed and the listeners. Thread safety:
// single-threaded.
#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

struct PriceUpdate {
    std::string symbol;
    int cents = 0;
};

class PriceListener {
public:
    virtual ~PriceListener() = default;
    virtual void on_price(const PriceUpdate& update) = 0;
};

// [snippet:naive-feed]
// FLAWED: the shortest possible subject. It stores the address of each
// attached listener and calls them all in publish. Nothing ties a
// listener's lifetime to its place in the list, and nothing protects the
// loop in publish from a listener that changes the list. Both mistakes
// compile cleanly; they show up only at run time, as undefined behaviour.
class NaiveFeed final {
public:
    // Stores the listener's address. The caller must remember to call
    // detach before the listener is destroyed; nothing makes them.
    void attach(PriceListener& listener) { listeners_.push_back(&listener); }
    // std::erase (C++20) removes every element equal to this address. The
    // elements after it move one place towards the front, so the vector
    // gets shorter and every later element changes index.
    void detach(PriceListener& listener) { std::erase(listeners_, &listener); }
    void publish(const PriceUpdate& update) {
        // A range-for works out begin() and end() once, before the first
        // pass, and then just steps an iterator from one to the other. If
        // the vector changes during the loop, those saved iterators no
        // longer describe it (they are "invalidated").
        for (PriceListener* listener : listeners_) {  // iterators into listeners_
            // If the listener has been destroyed, this calls through a
            // dangling pointer: undefined behaviour (first bug, below).
            listener->on_price(update);
        }
    }
private:
    std::vector<PriceListener*> listeners_;  // owns nothing; knows nothing of lifetimes
};
// [/snippet:naive-feed]

class Printer final : public PriceListener {
public:
    explicit Printer(std::string name) : name_{std::move(name)} {}
    void on_price(const PriceUpdate& update) override {
        std::cout << name_ << " heard " << update.symbol << '\n';
    }
private:
    std::string name_;
};

// [snippet:detach-during-notify]
// Detaches itself from inside on_price, while publish is looping.
// It wants to hear one update and then leave, which is a fair request
// (FR-4); the bug is that NaiveFeed's loop cannot survive it.
class OneShot final : public PriceListener {
public:
    explicit OneShot(NaiveFeed& feed) : feed_{feed} {}
    void on_price(const PriceUpdate&) override {
        // detach runs std::erase on listeners_ while publish's range-for is
        // still walking it with iterators it saved before the loop began.
        feed_.detach(*this);  // BUG: erases from the vector publish is iterating
    }
private:
    NaiveFeed& feed_;
};
// [/snippet:detach-during-notify]

int main() {
    // [snippet:dangling]
    // FLAWED: a listener destroyed without detaching.
    NaiveFeed feed;
    {
        Printer printer{"printer"};
        feed.attach(printer);  // the feed stores &printer
        // No detach here: nothing in NaiveFeed's design asks for one.
    }  // printer is destroyed, but the feed still holds its address
    // publish reads the stored pointer and calls on_price through it. The
    // object it pointed at no longer exists, so this is undefined
    // behaviour: it may crash, print garbage, or seem to work.
    feed.publish({"ACME", 100});  // BUG: calls a member function of a dead object
    // [/snippet:dangling]

    // [snippet:detach-run]
    // FLAWED: a listener that detaches itself during a notification.
    // The vector is [once, a, b], so publish's loop saves end() as "just
    // after the third element".
    NaiveFeed second;
    OneShot once{second};
    Printer a{"a"};
    Printer b{"b"};
    second.attach(once);
    second.attach(a);
    second.attach(b);
    // First pass: once.on_price erases `once`, so a and b move down to
    // indexes 0 and 1 and the size becomes 2. From then on, any use of the
    // loop's iterator is undefined behaviour. What happened in our runs:
    // a was never called and b was called twice. Working out why, step by
    // step, is part 1 of the page's exercise.
    second.publish({"BOLT", 200});  // BUG: the loop's iterators are invalid
    // [/snippet:detach-run]
}
