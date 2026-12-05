#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>

#include "sink.hpp"

// [snippet:decorator]
// A sink that changes or watches the bytes, then passes them on to the
// sink it wraps. It owns the sink it wraps.
//
// The idea: a decorator IS a Sink (it derives from Sink), so it can stand
// wherever a Sink is expected, and it HAS a Sink (next_), which it writes
// to after doing its own step. Because the wrapped sink can itself be a
// decorator, decorators stack into a chain: counting, around compressing,
// around encrypting, around the real storage.
//
// SinkDecorator does not override write, so it is still abstract: only
// the concrete decorators below, which do, can be created.
class SinkDecorator : public Sink {
protected:
    // `protected`: only classes derived from SinkDecorator can call these.
    // The constructor takes the next sink by value as a std::unique_ptr,
    // so the caller must hand over ownership with std::move (or pass a
    // fresh std::make_unique). Throws std::invalid_argument if next is
    // null, so a decorator always has somewhere to write.
    explicit SinkDecorator(std::unique_ptr<Sink> next);  // throws if null

    // The sink to pass the bytes on to. Returns a reference, not the
    // std::unique_ptr: derived classes may use the next sink, but cannot
    // take it away or replace it. Safe to use without a null check,
    // because the constructor refused a null pointer.
    Sink& next() { return *next_; }

private:
    // Sole owner of the next sink. When this decorator is destroyed, the
    // unique_ptr destroys the next sink, which destroys the one after it,
    // and so on: destroying the outermost sink tears down the whole chain.
    std::unique_ptr<Sink> next_;
};
// [/snippet:decorator]

// [snippet:rle]
// Run-length encoding: each run of up to 255 equal bytes becomes two
// bytes, the length of the run and the byte. A stand-in for compression.
// "aaab" becomes 03 'a' 01 'b'. A run longer than 255 is split, because
// one byte cannot hold a larger count.
class RleSink final : public SinkDecorator {
public:
    explicit RleSink(std::unique_ptr<Sink> next);

    void write(std::string_view bytes) override;
};
// [/snippet:rle]

// [snippet:xor]
// XOR with a repeating key: a stand-in for encryption that is easy to
// check by hand. It is NOT secure. Each byte is combined with one byte of
// the key, k, 3, y, k, 3, y, ... for the key "k3y". XORing twice with the
// same key byte gives the original byte back, which is how xor_with in
// codec.hpp reads the data back.
class XorSink final : public SinkDecorator {
public:
    // Takes the key by value and moves it into key_, so a caller who
    // passes a temporary string pays for no extra copy.
    XorSink(std::unique_ptr<Sink> next, std::string key);  // throws for an empty key

    void write(std::string_view bytes) override;

private:
    std::string key_;  // never empty: the constructor checks
    // Index into key_ of the key byte for the next byte written. It is a
    // member, not a local variable, so it carries on from one write to
    // the next: writing "ab" then "cd" gives the same bytes as "abcd".
    std::size_t position_ = 0;  // the key byte for the next byte written
};
// [/snippet:xor]

// [snippet:counting]
// Passes the bytes on unchanged, and counts them. It counts the bytes
// that reach it, so what it counts depends on where it sits in the chain:
// outermost, it counts what the app wrote; innermost, what is stored.
class CountingSink final : public SinkDecorator {
public:
    explicit CountingSink(std::unique_ptr<Sink> next);

    void write(std::string_view bytes) override;
    std::size_t count() const { return count_; }

private:
    std::size_t count_ = 0;  // total bytes over every write so far
};
// [/snippet:counting]
