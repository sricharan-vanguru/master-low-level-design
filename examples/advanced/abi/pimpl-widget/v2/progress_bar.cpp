// widgets 1.1.

#include "widgets/progress_bar.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>

namespace widgets {

// [snippet:impl-v2]
// 1.1 adds a field and puts it first. In a class whose fields were in
// its header, that would change the size and every offset that programs
// were compiled with. Here no program knows Impl's size or layout.
struct ProgressBar::Impl {
    std::string label;  // empty means "no label"
    int total;
    int done = 0;
};

// The one place the release number lives at run time: 1.1 here.
Version library_version() noexcept { return {1, 1}; }

ProgressBar::ProgressBar(int total) {
    if (total <= 0) throw std::invalid_argument("a progress bar needs a positive total");
    // The fields are set in order: {} makes label an empty string, then
    // total; done keeps its default, 0. Only this line had to change,
    // because label now comes first.
    impl_ = std::make_unique<Impl>(Impl{{}, total});
}
// [/snippet:impl-v2]

ProgressBar::~ProgressBar() = default;

ProgressBar::ProgressBar(const ProgressBar& other)
    : impl_(other.impl_ ? std::make_unique<Impl>(*other.impl_) : nullptr) {}

ProgressBar& ProgressBar::operator=(const ProgressBar& other) {
    if (this != &other) {
        // The copy is made before impl_ changes: if it throws, *this is unchanged.
        impl_ = other.impl_ ? std::make_unique<Impl>(*other.impl_) : nullptr;
    }
    return *this;
}

ProgressBar::ProgressBar(ProgressBar&&) noexcept = default;
ProgressBar& ProgressBar::operator=(ProgressBar&&) noexcept = default;

void ProgressBar::advance(int steps) {
    if (steps < 0) throw std::invalid_argument("a progress bar cannot go back");
    const int left = impl_->total - impl_->done;
    impl_->done += steps < left ? steps : left;
}

int ProgressBar::done() const { return impl_->done; }
int ProgressBar::total() const { return impl_->total; }

// [snippet:render-v2]
// The same arithmetic as 1.0; only the start of the text is new.
std::string ProgressBar::render(int width) const {
    if (width <= 0) throw std::invalid_argument("a progress bar needs a positive width");
    // long long, because done * width may not fit in an int.
    const auto filled = static_cast<std::size_t>(static_cast<long long>(impl_->done) * width /
                                                 impl_->total);
    const long long percent = static_cast<long long>(impl_->done) * 100 / impl_->total;
    // Without a label, the text is exactly what 1.0 produced, so programs
    // written for 1.0 see no change in behaviour either.
    // Both sides of ?: become a std::string: "[" alone, or the label, a
    // space, and "[".
    std::string text = impl_->label.empty() ? "[" : impl_->label + " [";
    text.append(filled, '#');
    text.append(static_cast<std::size_t>(width) - filled, '.');
    text += "] " + std::to_string(percent) + '%';
    return text;
}

// The new function of 1.1, and its new exported symbol. It takes the
// string by value: a call with a literal, such as set_label("upload"),
// builds the parameter directly, and a call with a named string copies
// it. Then std::move moves the parameter into Impl, which is cheap. Not
// const: it changes the bar.
void ProgressBar::set_label(std::string label) { impl_->label = std::move(label); }
// [/snippet:render-v2]

}  // namespace widgets
