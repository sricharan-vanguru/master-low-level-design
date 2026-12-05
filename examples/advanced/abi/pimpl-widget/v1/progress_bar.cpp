// widgets 1.0.

#include "widgets/progress_bar.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>

namespace widgets {

// [snippet:impl-v1]
// The definition the header left out. Only this file sees it, so a later
// release may add, remove, or reorder these fields.
struct ProgressBar::Impl {
    int total;  // no default: the constructor always sets it
    int done = 0;
};

// The braces build a Version with major 1 and minor 0.
Version library_version() noexcept { return {1, 0}; }

// Checks the argument before allocating anything. Impl{total} sets total
// and leaves done at its default, 0; make_unique puts that Impl on the
// heap, the one allocation a ProgressBar makes. If anything throws, no
// ProgressBar exists and nothing leaks.
ProgressBar::ProgressBar(int total) {
    if (total <= 0) throw std::invalid_argument("a progress bar needs a positive total");
    impl_ = std::make_unique<Impl>(Impl{total});
}

// "= default" here, not in the header: unique_ptr deletes the Impl, and
// this is a place where Impl is complete.
ProgressBar::~ProgressBar() = default;

// A deep copy: a new Impl that copies other's fields, so the two bars
// change independently. A moved-from other has no Impl, and its copy
// has none either.
ProgressBar::ProgressBar(const ProgressBar& other)
    : impl_(other.impl_ ? std::make_unique<Impl>(*other.impl_) : nullptr) {}

// Copy assignment. Assigning the new unique_ptr to impl_ deletes the old
// Impl only after the new one exists.
ProgressBar& ProgressBar::operator=(const ProgressBar& other) {
    if (this != &other) {  // bar = bar: nothing to do
        // The copy is made before impl_ changes: if it throws, *this is unchanged.
        impl_ = other.impl_ ? std::make_unique<Impl>(*other.impl_) : nullptr;
    }
    return *this;
}

// Moving a unique_ptr copies the address and sets the source to null: no
// allocation, so it cannot throw. Move assignment also deletes the Impl
// the target had. The moved-from bar has no Impl, so calling advance,
// done, total, or render on it would follow a null pointer.
ProgressBar::ProgressBar(ProgressBar&&) noexcept = default;
ProgressBar& ProgressBar::operator=(ProgressBar&&) noexcept = default;

// Adds steps, but never past total: it adds the smaller of steps and what
// is left. Comparing with left first also means done + steps is never
// computed, so a huge steps cannot overflow.
void ProgressBar::advance(int steps) {
    if (steps < 0) throw std::invalid_argument("a progress bar cannot go back");
    const int left = impl_->total - impl_->done;
    impl_->done += steps < left ? steps : left;
}

int ProgressBar::done() const { return impl_->done; }
int ProgressBar::total() const { return impl_->total; }

// Builds "[", then filled '#' cells, then '.' for the rest of width,
// then "] " and the percentage. Both divisions are integer divisions, so
// they round down: 1 of 3 is 33%. Because done never passes total,
// filled is never more than width.
std::string ProgressBar::render(int width) const {
    if (width <= 0) throw std::invalid_argument("a progress bar needs a positive width");
    // long long, because done * width may not fit in an int.
    const auto filled = static_cast<std::size_t>(static_cast<long long>(impl_->done) * width /
                                                 impl_->total);
    const long long percent = static_cast<long long>(impl_->done) * 100 / impl_->total;
    std::string text = "[";
    // append(count, character) adds that many copies of the character.
    text.append(filled, '#');
    text.append(static_cast<std::size_t>(width) - filled, '.');  // the empty cells
    // "] " + a std::string gives a std::string, so the + chain works.
    text += "] " + std::to_string(percent) + '%';
    return text;
}
// [/snippet:impl-v1]

}  // namespace widgets
