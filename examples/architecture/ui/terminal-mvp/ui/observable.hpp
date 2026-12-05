#pragma once

#include <functional>
#include <utility>

#include "signal.hpp"

namespace ui {

// [snippet:observable]
// A value that announces its changes: the "property" a view binds to.
// It is a template: T is the type of the value, so Observable<std::string>
// holds a string and Observable<std::vector<std::string>> holds lines of
// text. T must support `==`, which set uses to spot a real change.
// Owns its value and its Signal; listeners are told after each change and
// read the new value with get().
template <typename T>
class Observable {
public:
    // Starts with the given value, or with T's empty value (`T{}`, such as
    // an empty string) if none is given.
    explicit Observable(T value = T{}) : value_{std::move(value)} {}

    const T& get() const { return value_; }

    // Notifies only when the value really changes, so a view redraws
    // only what is new.
    // Order matters: the value is stored first and the listeners are called
    // after, so a listener that calls get() sees the new value.
    void set(T value) {
        if (value == value_) return;  // same value: nobody is told anything
        value_ = std::move(value);    // take over the argument, no second copy
        changed_.emit();
    }

    // Connects a listener, as Roster::on_change does. Keep the returned
    // Subscription for as long as the listener should be called.
    [[nodiscard]] Subscription subscribe(std::function<void()> listener) const {
        return changed_.connect(std::move(listener));
    }

private:
    T value_;
    Signal changed_;
};
// [/snippet:observable]

}  // namespace ui
