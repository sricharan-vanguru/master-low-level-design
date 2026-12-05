#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace locker {

// [snippet:codes]
// Where pickup codes come from. The bank asks for a code on each deposit
// and does not care how it is made, so the tests and the demo can pass
// ScriptedCodes and know every code in advance.
//
// What a real locker needs instead (none of it is built here):
// - codes from a cryptographically secure random generator (a CSPRNG,
//   such as the one the operating system provides). Never std::rand or
//   std::mt19937: their next outputs can be worked out from earlier ones.
// - enough digits that guessing is hopeless within the attempt limit.
// - rate limiting: a few wrong codes per screen, then a growing pause, so
//   nobody can try codes one after another until one opens a door.
// - storing only a hash of each code, so a copy of the database cannot
//   open compartments, and comparing in constant time.
class CodeSource {
public:
    virtual ~CodeSource() = default;
    // Returns a new code. It may throw; the bank asks before it changes
    // anything, so a throw leaves the bank as it was.
    [[nodiscard]] virtual std::string next_code() = 0;

protected:
    CodeSource() = default;
    CodeSource(const CodeSource&) = default;
    CodeSource& operator=(const CodeSource&) = default;
};

// Hands out the codes it was given, in order. Once they run out it throws
// std::out_of_range, which the tests use to make the source fail.
class ScriptedCodes final : public CodeSource {
public:
    explicit ScriptedCodes(std::vector<std::string> codes) : codes_(std::move(codes)) {}

    [[nodiscard]] std::string next_code() override {
        if (next_ == codes_.size()) throw std::out_of_range("no scripted codes left");
        std::string code = codes_[next_];  // copy first: if the copy throws, next_ is unchanged
        ++next_;
        return code;
    }

    // How many codes have been handed out so far.
    [[nodiscard]] std::size_t used() const { return next_; }

private:
    std::vector<std::string> codes_;
    std::size_t next_ = 0;  // index of the next code to hand out
};
// [/snippet:codes]

}  // namespace locker
