#pragma once

// Helpers shared by the tests: two test doubles for the service's ports,
// a temporary file that cleans up after itself, and a readable summary
// of a result for LLD_CHECK_EQ.

#include "service.hpp"

#include <filesystem>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace lockers::testing {

// [snippet:doubles]
// A clock that moves only when the test says so.
// It starts at the time given and stays there until advance() is called,
// so a test can jump 72 hours ahead in an instant and knows the exact
// time the service will read.
class ManualClock final : public Clock {
public:
    explicit ManualClock(Minutes start) : now_(start) {}
    [[nodiscard]] Minutes now() const override { return now_; }
    void advance(Minutes by) { now_ += by; }  // move the time forward by `by`

private:
    Minutes now_;
};

// Hands out the codes it was given, in order.
// Given {"AAAAAA", "BBBBBB"}, the first next() returns "AAAAAA" and the
// second "BBBBBB". Asking for more than it was given throws
// std::logic_error: that is a mistake in the test, not in the service.
class ListCodes final : public CodeSource {
public:
    // Takes the list by value and moves it in: no second copy is made.
    explicit ListCodes(std::vector<std::string> codes) : codes_(std::move(codes)) {}
    [[nodiscard]] std::string next() override {
        if (used_ == codes_.size()) throw std::logic_error("ListCodes: out of codes");
        // used_++ reads the current position, then moves on by one: return
        // the next unused code, and remember it is now used.
        return codes_[used_++];
    }

private:
    std::vector<std::string> codes_;
    std::size_t used_ = 0;  // how many codes have been handed out so far
};
// [/snippet:doubles]

// A unique path in the temporary directory; the file, and the save's
// temporary file, are removed when this object is destroyed.
class TempFile {
public:
    TempFile() {
        std::random_device device;
        path_ = std::filesystem::temp_directory_path() /
                ("lld-lockers-test-" + std::to_string(device()) + "-" +
                 std::to_string(device()) + ".txt");
    }
    TempFile(const TempFile&) = delete;
    TempFile& operator=(const TempFile&) = delete;
    ~TempFile() {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
        std::filesystem::remove_all(std::filesystem::path(path_) += ".tmp", ignored);
    }
    [[nodiscard]] const std::filesystem::path& path() const noexcept { return path_; }

private:
    std::filesystem::path path_;
};

// "compartment 2", or the refusal's name, such as "no space".
inline std::string outcome(const DropOffResult& result) {
    if (const auto* r = std::get_if<Reservation>(&result)) {
        return "compartment " + std::to_string(r->compartment);
    }
    return refusal_name(std::get<Refusal>(result));
}

inline std::string outcome(const PickUpResult& result) {
    if (const auto* opened = std::get_if<Opened>(&result)) {
        return "opens " + std::to_string(opened->compartment);
    }
    return refusal_name(std::get<Refusal>(result));
}

}  // namespace lockers::testing
