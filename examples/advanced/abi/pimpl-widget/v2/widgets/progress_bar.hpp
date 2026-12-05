#pragma once

// The public header of widgets 1.1. Compared with 1.0, it adds one
// member function, set_label, and changes the minor version; nothing
// that 1.0 declared has changed.

#include "widgets/export.hpp"

#include <memory>
#include <string>

namespace widgets {

inline constexpr int header_major = 1;
inline constexpr int header_minor = 1;

struct Version {
    int major;
    int minor;
};

WIDGETS_API Version library_version() noexcept;

// [snippet:header-v2]
// The same class as in 1.0, line for line, plus set_label. Each function
// of 1.0 keeps its exact parameters, so its mangled name, the name old
// programs ask the library for, is unchanged. The private part is the
// same too: still one pointer to an Impl that programs cannot see.
class WIDGETS_API ProgressBar {
public:
    explicit ProgressBar(int total);  // total must be positive

    // All five still defined in the library, where Impl is complete.
    ~ProgressBar();
    ProgressBar(const ProgressBar& other);
    ProgressBar& operator=(const ProgressBar& other);
    ProgressBar(ProgressBar&& other) noexcept;
    ProgressBar& operator=(ProgressBar&& other) noexcept;

    void advance(int steps);  // steps must not be negative; stops at total
    [[nodiscard]] int done() const;
    [[nodiscard]] int total() const;
    [[nodiscard]] std::string render(int width) const;  // width: cells between [ and ]

    // Added in 1.1: text shown before the bar. A new non-virtual member
    // function adds a symbol to the library and changes nothing that
    // programs built with 1.0 depend on.
    void set_label(std::string label);  // an empty label means none

private:
    struct Impl;  // still only declared; 1.1 changes its fields
    std::unique_ptr<Impl> impl_;  // null only in a moved-from ProgressBar
};
// [/snippet:header-v2]

}  // namespace widgets
