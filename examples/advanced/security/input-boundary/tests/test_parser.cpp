#include "byte_reader.hpp"
#include "packet.hpp"
#include "wire.hpp"

#include <lld_test.hpp>

#include <cstdint>
#include <limits>
#include <ostream>
#include <string>
#include <vector>

using meters::encode;
using meters::Limits;
using meters::Packet;
using meters::PacketSpec;
using meters::parse_packet;
using meters::ParseError;
using meters::ParseResult;

namespace meters {
std::ostream& operator<<(std::ostream& out, ParseError error) { return out << error_name(error); }
}  // namespace meters

namespace {

// The error, or "parsed" if the packet was accepted.
std::string outcome(const ParseResult& result) {
    if (const auto* error = std::get_if<ParseError>(&result)) return std::string(meters::error_name(*error));
    return "parsed";
}

std::string parse_spec(const PacketSpec& spec) { return outcome(parse_packet(encode(spec), Limits{})); }

}  // namespace

LLD_TEST(an_honest_packet_parses_into_checked_values) {
    const ParseResult result = parse_packet(encode(PacketSpec{}), Limits{});
    const auto* packet = std::get_if<Packet>(&result);
    LLD_CHECK(packet != nullptr);
    LLD_CHECK_EQ(packet->device_id, "meter-7");
    LLD_CHECK(packet->token.equals(meters::bytes_of("correct-horse-battery")));
    LLD_CHECK_EQ(packet->readings.size(), std::size_t{3});
    LLD_CHECK_EQ(packet->readings[2].offset_seconds, 1800u);
    LLD_CHECK_EQ(packet->readings[2].value_milli, -40);
}

// [snippet:parser-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure if
// the condition is false; LLD_CHECK_EQ(actual, expected) does the same for
// actual == expected and prints both values when they differ. They come from
// the site's small test header, lld_test.hpp. Two helpers defined above
// these tests: encode(spec) builds the bytes of a PacketSpec (an honest
// packet unless a field is changed), and parse_spec(spec) parses those bytes
// with the default Limits and returns the ParseError's name, or "parsed".

// Sets up: the honest 59-byte packet. Proves: each of its 59 shorter
// prefixes, from 0 to 58 bytes, is refused with some ParseError.
LLD_TEST(every_cut_off_packet_is_rejected) {
    const std::vector<std::byte> whole = encode(PacketSpec{});
    for (std::size_t length = 0; length < whole.size(); ++length) {
        // A new vector of the first `length` bytes, copied from an iterator
        // range. The static_cast is there because iterator arithmetic takes
        // a signed number and length is an unsigned std::size_t.
        const std::vector<std::byte> cut(whole.begin(), whole.begin() + static_cast<long>(length));
        // holds_alternative asks the variant "do you hold a ParseError?".
        LLD_CHECK(std::holds_alternative<ParseError>(parse_packet(cut, Limits{})));
    }
}

// Sets up: the attack from Step 1, a count of 8193 with one reading.
// Proves: the count limit refuses it before it is ever multiplied.
LLD_TEST(a_count_that_would_wrap_is_rejected_before_any_arithmetic) {
    PacketSpec wrap;
    wrap.count = 8193;  // 8193 * 8 wraps to 8 in 16 bits
    wrap.readings = {{0, 1}};
    LLD_CHECK_EQ(parse_spec(wrap), "bad_reading_count");
}

// Proves both edges of the count rule: 0 readings is refused, exactly 100
// (the limit) is accepted, and 101 is refused.
LLD_TEST(the_reading_count_must_be_between_one_and_the_limit) {
    PacketSpec spec;
    spec.readings.clear();  // count 0
    LLD_CHECK_EQ(parse_spec(spec), "bad_reading_count");
    // Offsets 0, 60, ..., 5940: one a minute, increasing, within a day.
    for (std::uint32_t i = 0; i < 100; ++i) spec.readings.push_back({i * 60, 0});
    LLD_CHECK_EQ(parse_spec(spec), "parsed");
    spec.readings.push_back({100 * 60, 0});  // the 101st reading
    LLD_CHECK_EQ(parse_spec(spec), "bad_reading_count");
}

// Each bad ID breaks one rule: empty, an uppercase letter, a space, a
// newline, a non-ASCII letter (the two bytes C3 A9 are the UTF-8 for é),
// and 33 characters, one too many. Then 32 characters, the most allowed,
// must still parse: the test checks the edge from both sides.
LLD_TEST(the_device_id_is_checked_against_an_allow_list) {
    const std::vector<std::string> bad_ids{"", "Meter-7", "meter 7", "meter-7\n",
                                           "m\xc3\xa9ter", std::string(33, 'a')};
    for (const std::string& id : bad_ids) {
        PacketSpec spec;
        spec.device_id = id;
        LLD_CHECK_EQ(parse_spec(spec), "bad_device_id");
    }
    PacketSpec longest;
    longest.device_id = std::string(32, 'a');
    LLD_CHECK_EQ(parse_spec(longest), "parsed");
}
// [/snippet:parser-tests]

LLD_TEST(size_magic_version_token_and_trailing_bytes_are_checked) {
    LLD_CHECK_EQ(outcome(parse_packet(std::vector<std::byte>(1025), Limits{})), "too_large");
    PacketSpec spec;
    spec.magic = "MZ";
    LLD_CHECK_EQ(parse_spec(spec), "bad_magic");
    spec = PacketSpec{};
    spec.version = 2;
    LLD_CHECK_EQ(parse_spec(spec), "unsupported_version");
    spec = PacketSpec{};
    spec.token = std::string(15, 't');
    LLD_CHECK_EQ(parse_spec(spec), "bad_token_length");
    spec.token = std::string(65, 't');
    LLD_CHECK_EQ(parse_spec(spec), "bad_token_length");
    std::vector<std::byte> extra = encode(PacketSpec{});
    extra.push_back(std::byte{0});
    LLD_CHECK_EQ(outcome(parse_packet(extra, Limits{})), "trailing_bytes");
}

LLD_TEST(offsets_start_at_zero_increase_and_stay_within_a_day) {
    PacketSpec spec;
    spec.readings = {{5, 0}};
    LLD_CHECK_EQ(parse_spec(spec), "bad_offsets");
    spec.readings = {{0, 0}, {0, 0}};
    LLD_CHECK_EQ(parse_spec(spec), "bad_offsets");
    spec.readings = {{0, 0}, {86'401, 0}};
    LLD_CHECK_EQ(parse_spec(spec), "bad_offsets");
    spec.readings = {{0, 0}, {86'400, 0}};
    LLD_CHECK_EQ(parse_spec(spec), "parsed");
}

LLD_TEST(negative_values_survive_the_trip_through_unsigned_bytes) {
    PacketSpec spec;
    spec.readings = {{0, -1}, {1, std::numeric_limits<std::int32_t>::min()}};
    const ParseResult result = parse_packet(encode(spec), Limits{});
    const auto& readings = std::get<Packet>(result).readings;
    LLD_CHECK_EQ(readings[0].value_milli, -1);
    LLD_CHECK_EQ(readings[1].value_milli, std::numeric_limits<std::int32_t>::min());
}

LLD_TEST(a_reader_refuses_a_length_larger_than_what_is_left) {
    const std::vector<std::byte> bytes(4);
    meters::ByteReader in(bytes);
    LLD_CHECK(in.u8().has_value());
    LLD_CHECK(!in.take(std::numeric_limits<std::size_t>::max()).has_value());
    LLD_CHECK_EQ(in.remaining(), std::size_t{3});  // nothing consumed by the failed read
    LLD_CHECK(!in.u32().has_value());
    LLD_CHECK(in.take(3).has_value());
    LLD_CHECK_EQ(in.remaining(), std::size_t{0});
}

// [snippet:mutation-test]
// Changes every byte of an honest packet to a few chosen values, one at
// a time, and parses each result. Whatever the parser decides, it must
// decide safely: the sanitizer builds fail on any read outside the
// input, and an accepted packet must still respect the limits.
LLD_TEST(single_byte_changes_never_break_the_parser) {
    const std::vector<std::byte> honest = encode(PacketSpec{});
    int accepted = 0;
    for (std::size_t at = 0; at < honest.size(); ++at) {
        // 59 positions times 5 values: 295 packets, each one byte off.
        for (const unsigned value : {0x00u, 0x01u, 0x7fu, 0x80u, 0xffu}) {
            std::vector<std::byte> changed = honest;  // a fresh copy each time
            changed[at] = static_cast<std::byte>(value);
            const ParseResult result = parse_packet(changed, Limits{});
            // Most changes are refused, which needs no check here. For the
            // ones that parse, the limits must still hold.
            if (const auto* packet = std::get_if<Packet>(&result)) {
                ++accepted;
                LLD_CHECK(packet->readings.size() <= Limits{}.max_readings);
                LLD_CHECK(!packet->device_id.empty() && packet->device_id.size() <= 32);
            }
        }
    }
    // Changes to the token bytes and the reading values are still valid
    // packets; the checks above ran on each of them.
    LLD_CHECK(accepted > 0);
}
// [/snippet:mutation-test]
