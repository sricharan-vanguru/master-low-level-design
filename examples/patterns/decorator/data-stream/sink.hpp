#pragma once

#include <string>
#include <string_view>

// [snippet:sink]
// Anything bytes can be written to: a file, a socket, or another sink.
// This is the one interface every piece of a chain shares. Code that holds
// a Sink& or a std::unique_ptr<Sink> calls write() without knowing whether
// it is talking to the real storage or to a decorator in front of it.
// Sink is abstract (write is pure virtual, `= 0`), so nobody can create a
// plain Sink, only an object of a class derived from it.
class Sink {
public:
    // `= default` asks the compiler for the ordinary do-nothing
    // constructor. It must be written out, because declaring the copy
    // constructor below stops the compiler from providing one by itself.
    Sink() = default;
    // `= delete` forbids copying a sink, both as Sink b{a} and as b = a.
    // Copying through a Sink& would copy only the Sink part (slicing), and
    // copying a chain by accident would give two chains one string. With
    // copying deleted and no move declared, sinks cannot be moved either;
    // they live behind std::unique_ptr, and moving the pointer is enough.
    Sink(const Sink&) = delete;
    Sink& operator=(const Sink&) = delete;
    // Virtual, because a chain is destroyed through a std::unique_ptr<Sink>
    // that really points at, say, a CountingSink. A virtual destructor
    // makes sure the derived class's destructor runs too.
    virtual ~Sink() = default;

    // Hands some bytes to the sink. std::string_view is a cheap, read-only
    // view of characters that someone else owns: nothing is copied, and a
    // sink must not keep the view after write returns. `= 0` makes this
    // pure virtual: every concrete sink must say what writing means.
    virtual void write(std::string_view bytes) = 0;
};

// The end of a chain: appends to a string the caller owns. It stands in
// for a file, so that the tests can read what was written. `final` means
// no class may derive from MemorySink.
class MemorySink final : public Sink {
public:
    // Keeps the address of the caller's string; the string is not copied.
    // `explicit` stops a std::string from turning into a MemorySink when
    // nobody asked for one.
    explicit MemorySink(std::string& out) : out_{&out} {}

    // `override` asks the compiler to check that this really replaces
    // Sink::write. append adds the bytes at the end of the string, so the
    // bytes of several writes pile up in the order they were written.
    void write(std::string_view bytes) override { out_->append(bytes); }

private:
    std::string* out_;  // borrowed: the string must outlive the sink
};
// [/snippet:sink]
