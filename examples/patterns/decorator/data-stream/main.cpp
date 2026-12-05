#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include <utility>

#include "before.hpp"
#include "codec.hpp"
#include "decorators.hpp"
#include "sink.hpp"

namespace {

// Shows bytes as two-digit hexadecimal numbers separated by spaces, so
// that unprintable bytes such as the run counts can be read: "08 61".
// The cast to unsigned char keeps a byte above 127 from printing as a
// negative number. two has room for two digits and the closing '\0'.
std::string hex(const std::string& bytes) {
    std::string out;
    for (const char byte : bytes) {
        char two[4];
        std::snprintf(two, sizeof two, "%02x", static_cast<unsigned char>(byte));
        out += out.empty() ? "" : " ";
        out += two;
    }
    return out;
}

}  // namespace

int main() {
    const std::string record = "aaaaaaaabbbbbbbbcccccccc";
    const std::string key = "k3y";
    std::cout << "record: " << record << " (" << record.size() << " bytes)\n";

    {
        // [snippet:before-usage]
        std::string file;  // stands in for the file; the writer borrows it
        // The options are chosen by naming fields: compress, and encrypt
        // with key. The order of the steps cannot be chosen.
        before::RecordWriter writer{file, {.compress = true, .key = key}};
        writer.write(record);
        std::cout << "before: " << file.size() << " bytes written\n";
        // [/snippet:before-usage]
    }

    // [snippet:usage]
    // A chain of one decorator. std::make_unique<MemorySink>(compressed)
    // creates a MemorySink on the heap and returns the std::unique_ptr
    // that owns it; RleSink's constructor takes that ownership. rle_only
    // itself is a local variable, destroyed (with its MemorySink) at the
    // end of main.
    std::string compressed;
    RleSink rle_only{std::make_unique<MemorySink>(compressed)};
    rle_only.write(record);
    std::cout << "compressed: " << hex(compressed) << "\n";

    // Count, then compress, then encrypt. The chain is built from the
    // file outwards; the outermost sink sees the bytes first.
    // C++ evaluates the innermost make_unique first: MemorySink, then the
    // XorSink around it, then RleSink, then CountingSink. Each one takes
    // ownership of the sink created just before it.
    std::string file;  // declared before the chain, so it outlives it
    auto counting = std::make_unique<CountingSink>(
        std::make_unique<RleSink>(std::make_unique<XorSink>(std::make_unique<MemorySink>(file), key)));
    // Take a reference to the CountingSink now, while `counting` still
    // has the type std::unique_ptr<CountingSink>: once it is stored as a
    // std::unique_ptr<Sink>, count() can no longer be reached through it.
    const CountingSink& counter = *counting;  // observer: the chain owns it
    // std::move hands ownership to `sink` and leaves `counting` empty. The
    // CountingSink itself stays where it is on the heap, so `counter`
    // still refers to it.
    std::unique_ptr<Sink> sink = std::move(counting);
    // One call. Each sink does its step and calls the next one's write.
    sink->write(record);
    std::cout << "compress, then encrypt: " << counter.count() << " in, " << file.size() << " out\n";
    // Undo in reverse: the last step applied (XOR) is undone first.
    std::cout << "  read back: " << rle_decode(xor_with(file, key)) << "\n";

    // The same decorators in the other order.
    // Here XorSink is outermost, so it sees the record first and RleSink
    // compresses the XORed bytes.
    std::string other;
    std::unique_ptr<Sink> reordered =
        std::make_unique<XorSink>(std::make_unique<RleSink>(std::make_unique<MemorySink>(other)), key);
    reordered->write(record);
    std::cout << "encrypt, then compress: " << record.size() << " in, " << other.size() << " out\n";
    // Reading back follows this chain's order in reverse: decompress
    // first, then undo the XOR.
    std::cout << "  read back: " << xor_with(rle_decode(other), key) << "\n";
    // [/snippet:usage]
}
