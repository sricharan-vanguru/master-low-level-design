// A program compiled against widgets 1.1, which uses set_label.

#include "widgets/progress_bar.hpp"

#include <iostream>

// [snippet:new-client]
int main() {
    // set_label arrived in 1.1. Checking the version first turns "the
    // library is too old" into a clear message, if the program gets this
    // far: see the page for when the system's loader stops it earlier.
    const widgets::Version running = widgets::library_version();
    // Compatible means the same major version and at least the minor version
    // this program was built with: 1.1 or 1.2 would do, 1.0 or 2.0 would not.
    if (running.major != widgets::header_major || running.minor < widgets::header_minor) {
        std::cerr << "needs widgets " << widgets::header_major << '.' << widgets::header_minor
                  << " or later, found " << running.major << '.' << running.minor << '\n';
        return 1;  // a non-zero exit status reports failure
    }

    widgets::ProgressBar bar(3);
    bar.set_label("upload");  // needs the 1.1 library
    for (int step = 0; step < 3; ++step) {
        bar.advance(1);
        std::cout << bar.render(12) << '\n';
    }
}
// [/snippet:new-client]
