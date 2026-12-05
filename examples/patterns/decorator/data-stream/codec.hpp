#pragma once

#include <string>
#include <string_view>

// [snippet:codec]
// Reading back what the decorators wrote. Undo the steps in the reverse
// of the order they were applied in. These are plain functions, not
// sinks: they take all the stored bytes at once and return the result.
//
// rle_decode turns each (count, byte) pair back into `count` copies of the
// byte. It throws std::invalid_argument if the input has an odd length (a
// count without its byte) or a count of 0, which RleSink never writes.
//
// xor_with XORs byte i with key[i % key.size()], starting at key byte 0.
// Because (b ^ k) ^ k == b, the same function both "encrypts" and
// "decrypts", as long as it starts where the XorSink started. It throws
// std::invalid_argument for an empty key.
std::string rle_decode(std::string_view encoded);  // throws for an odd length or a zero run
std::string xor_with(std::string_view bytes, std::string_view key);  // XOR undoes itself
// [/snippet:codec]
