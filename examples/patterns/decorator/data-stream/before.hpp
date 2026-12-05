#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace before {

// [snippet:before]
// Which steps to run. The `= false` and the empty string are defaults, so
// `{}` means "no steps", and a caller can name only the ones they want:
// {.compress = true, .key = "k3y"} (designated initializers, C++20).
struct Options {
    bool compress = false;
    std::string key;  // empty: do not encrypt
};

// Writes records to out: compressed if asked, then encrypted if asked.
// Every step lives inside this one class, in a fixed order, and the
// options choose which of them run.
class RecordWriter {
public:
    RecordWriter(std::string& out, Options options);

    void write(std::string_view bytes);

private:
    std::string* out_;  // borrowed: must outlive the writer
    Options options_;
    // The encryption step's state sits next to everything else's, in the
    // same class. It carries on from one write to the next.
    std::size_t position_ = 0;  // the key byte for the next byte
};
// [/snippet:before]

}  // namespace before
