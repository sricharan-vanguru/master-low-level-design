#include "decorators.hpp"

#include <stdexcept>
#include <utility>

// Takes ownership of the next sink, then refuses a null one. The check
// runs after next_ has taken the pointer, so it tests next_. If it throws,
// the half-built decorator is abandoned and next_ (empty here) frees
// nothing.
SinkDecorator::SinkDecorator(std::unique_ptr<Sink> next) : next_{std::move(next)} {
    if (!next_) {
        throw std::invalid_argument{"a decorator needs a sink to write to"};
    }
}

// Nothing to set up beyond the base: hand the next sink on to it.
RleSink::RleSink(std::unique_ptr<Sink> next) : SinkDecorator{std::move(next)} {}

// [snippet:rle-impl]
// Compresses this write's bytes into pairs (count, byte) and passes the
// pairs on. Each call is encoded on its own: a run split across two
// writes is stored as two runs. Never throws by itself.
void RleSink::write(std::string_view bytes) {
    std::string encoded;  // the pairs built so far
    std::size_t i = 0;    // where the current run starts
    while (i < bytes.size()) {
        // Measure the run that starts at i: keep going while there is a
        // next byte, the count still fits in one byte (at most 255), and
        // the next byte equals the first byte of the run. The order of
        // the tests matters: `i + run < bytes.size()` comes first, so
        // bytes[i + run] is never read past the end.
        std::size_t run = 1;
        while (i + run < bytes.size() && run < 255 && bytes[i + run] == bytes[i]) {
            ++run;
        }
        // Store the count as one byte, then the byte itself. The count is
        // 1 to 255; static_cast<char> squeezes it into a char, and
        // rle_decode reads it back as an unsigned char to get 1 to 255.
        encoded += static_cast<char>(run);
        encoded += bytes[i];
        i += run;  // jump to the first byte after this run
    }
    // This step is done: hand the result to whatever this sink wraps.
    next().write(encoded);
}
// [/snippet:rle-impl]

// [snippet:xor-impl]
// The next sink goes to the base class, and the key is moved into key_.
// Then an empty key is refused: `% key_.size()` in write would divide by
// zero. If this throws, the sink that was handed over is destroyed too.
XorSink::XorSink(std::unique_ptr<Sink> next, std::string key)
    : SinkDecorator{std::move(next)}, key_{std::move(key)} {
    if (key_.empty()) {
        throw std::invalid_argument{"the key must not be empty"};
    }
}

// Mixes each byte with the next byte of the key and passes the result on.
// The incoming bytes are a read-only view, so they are first copied into
// a string this function may change.
void XorSink::write(std::string_view bytes) {
    std::string mixed{bytes};
    // `char& byte` is a reference to each character in turn, so assigning
    // to byte changes the character inside mixed.
    for (char& byte : mixed) {
        // `^` is bitwise XOR. The two chars are promoted to int for it,
        // and static_cast<char> turns the result back into a char.
        byte = static_cast<char>(byte ^ key_[position_]);
        // Step to the next key byte, wrapping round to 0 after the last:
        // with "k3y", position_ goes 0, 1, 2, 0, 1, 2, ...
        position_ = (position_ + 1) % key_.size();
    }
    next().write(mixed);
}
// [/snippet:xor-impl]

// [snippet:counting-impl]
CountingSink::CountingSink(std::unique_ptr<Sink> next) : SinkDecorator{std::move(next)} {}

// Adds this write's size to the running total, then passes the very same
// bytes on: no copy, no change. The count goes up before next().write is
// called, so if a later sink throws, these bytes have already been counted.
void CountingSink::write(std::string_view bytes) {
    count_ += bytes.size();
    next().write(bytes);
}
// [/snippet:counting-impl]
