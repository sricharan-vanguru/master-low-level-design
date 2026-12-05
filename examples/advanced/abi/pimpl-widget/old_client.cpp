// A program compiled against widgets 1.0 and never recompiled. The build
// runs it twice: once with the 1.0 library and once with 1.1.

#include "widgets/progress_bar.hpp"

#include <iostream>

// [snippet:old-client]
// Prints the two versions, fills a bar of 8 steps in four calls, then
// copies the bar and replaces it. Every ProgressBar call below goes into
// whichever library is loaded; only the header constants and the size of
// a ProgressBar (one pointer) were fixed when this program was compiled.
int main() {
    const widgets::Version running = widgets::library_version();  // asks the loaded library
    // header_major and header_minor were copied from the 1.0 header, so this
    // program always prints 1.0 for them.
    std::cout << "compiled with widgets " << widgets::header_major << '.'
              << widgets::header_minor << ", running with " << running.major << '.'
              << running.minor << '\n';

    widgets::ProgressBar bar(8);  // the constructor allocates the Impl
    for (int step = 0; step < 4; ++step) {
        bar.advance(2);  // 2, 4, 6, then 8 of 8
        std::cout << bar.render(20) << '\n';
    }

    widgets::ProgressBar copy = bar;  // copy constructor: its own Impl
    // The temporary ProgressBar(5) is move-assigned into bar: bar takes the
    // temporary's Impl and deletes its old one, and the temporary, now
    // empty, is destroyed. copy is untouched.
    bar = widgets::ProgressBar(5);
    bar.advance(1);
    std::cout << "copy " << copy.done() << " of " << copy.total() << ", new bar "
              << bar.render(10) << '\n';
}
// [/snippet:old-client]
