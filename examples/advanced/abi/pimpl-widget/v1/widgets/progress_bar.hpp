#pragma once

// The public header of widgets 1.0.

#include "widgets/export.hpp"

#include <memory>
#include <string>

namespace widgets {

// [snippet:version]
// The version of the header a program was compiled with. These constants
// are copied into the program when it is compiled; library_version()
// asks the library that is actually loaded when the program runs.
inline constexpr int header_major = 1;
inline constexpr int header_minor = 0;

// A plain value type with two public fields. Programs see its layout, so
// it is frozen for every 1.x release: it can never gain a field.
struct Version {
    int major;
    int minor;
};

// Defined in the library, so it reports the release that is loaded, not
// the one this header came from. WIDGETS_API (from export.hpp) makes it
// visible to programs; noexcept promises it never throws.
WIDGETS_API Version library_version() noexcept;
// [/snippet:version]

// [snippet:header-v1]
// A text progress bar such as "[#####.....] 50%". Programs that use it
// see one pointer: the fields live in Impl, which only the library
// defines, so the library can change them without changing the size or
// layout of ProgressBar.
//
// WIDGETS_API, placed between "class" and the name, exports every member
// function of the class from the shared library (see export.hpp).
class WIDGETS_API ProgressBar {
public:
    // explicit: an int is never silently turned into a ProgressBar.
    // Throws std::invalid_argument if total is zero or less.
    explicit ProgressBar(int total);  // total must be positive

    // Declared here and defined in the library, where Impl is complete.
    // The destructor and both assignments delete an Impl, which needs its
    // full definition, and only progress_bar.cpp has it. Keeping all five
    // in the library also keeps the code that copies, moves, and destroys
    // an Impl there, where it changes along with Impl.
    ~ProgressBar();
    ProgressBar(const ProgressBar& other);  // deep copy: a new Impl
    ProgressBar& operator=(const ProgressBar& other);  // deep copy as well
    ProgressBar(ProgressBar&& other) noexcept;  // takes the pointer; other is left empty
    ProgressBar& operator=(ProgressBar&& other) noexcept;  // the same, by assignment

    void advance(int steps);  // steps must not be negative; stops at total
    // [[nodiscard]]: the compiler warns if a call's result is ignored.
    [[nodiscard]] int done() const;
    [[nodiscard]] int total() const;
    [[nodiscard]] std::string render(int width) const;  // width: cells between [ and ]

private:
    // Declared, not defined: Impl is an incomplete type here. Programs can
    // hold a pointer to it but cannot know its size or read its fields.
    struct Impl;
    std::unique_ptr<Impl> impl_;  // null only in a moved-from ProgressBar
};
// [/snippet:header-v1]

}  // namespace widgets
