#include "before.hpp"

#include <utility>

namespace before {

RecordWriter::RecordWriter(std::string& out, Options options)
    : out_{&out}, options_{std::move(options)} {}

// [snippet:before-impl]
// One function runs every step: make a changeable copy of the bytes,
// compress it if asked, encrypt it if asked, then append it to the
// string. The order, compress then encrypt, is fixed by the order of the
// two `if`s. The loops are the same ones RleSink and XorSink use later.
void RecordWriter::write(std::string_view bytes) {
    std::string data{bytes};  // a copy this function may change
    if (options_.compress) {
        // Run-length encoding: each run of up to 255 equal bytes becomes
        // (count, byte). `i + run < data.size()` is tested first, so
        // data[i + run] is never read past the end.
        std::string encoded;
        std::size_t i = 0;
        while (i < data.size()) {
            std::size_t run = 1;
            while (i + run < data.size() && run < 255 && data[i + run] == data[i]) {
                ++run;
            }
            encoded += static_cast<char>(run);  // the count, 1 to 255, as one byte
            encoded += data[i];
            i += run;  // on to the next run
        }
        // Replace data with the compressed bytes. std::move hands over
        // encoded's buffer instead of copying it; encoded is not used again.
        data = std::move(encoded);
    }
    if (!options_.key.empty()) {
        // XOR each byte with the next key byte, wrapping round the key.
        // `char& byte` changes the characters of data in place.
        for (char& byte : data) {
            byte = static_cast<char>(byte ^ options_.key[position_]);
            position_ = (position_ + 1) % options_.key.size();
        }
    }
    out_->append(data);
}
// [/snippet:before-impl]

}  // namespace before
