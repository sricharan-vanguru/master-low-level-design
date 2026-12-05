#include "codec.hpp"

#include <cstddef>
#include <stdexcept>

std::string rle_decode(std::string_view encoded) {
    if (encoded.size() % 2 != 0) {
        throw std::invalid_argument{"run-length data must come in pairs"};
    }
    std::string decoded;
    for (std::size_t i = 0; i < encoded.size(); i += 2) {
        const auto run = static_cast<unsigned char>(encoded[i]);
        if (run == 0) {
            throw std::invalid_argument{"a run cannot be empty"};
        }
        decoded.append(run, encoded[i + 1]);
    }
    return decoded;
}

std::string xor_with(std::string_view bytes, std::string_view key) {
    if (key.empty()) {
        throw std::invalid_argument{"the key must not be empty"};
    }
    std::string mixed{bytes};
    for (std::size_t i = 0; i < mixed.size(); ++i) {
        mixed[i] = static_cast<char>(mixed[i] ^ key[i % key.size()]);
    }
    return mixed;
}
