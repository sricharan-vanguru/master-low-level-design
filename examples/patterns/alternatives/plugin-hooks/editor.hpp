#pragma once

#include <functional>
#include <string>
#include <vector>

#include "document.hpp"

// [snippet:editor]
// Extensions are functions, not classes. Each hook is any callable with the
// right signature: a lambda, a function, or an object with operator().
// The editor owns a copy of each hook, and runs them in the order added.
class Editor final {
public:
    // std::function<void(Document&)> can hold any callable that can be
    // called with a Document&; anything it returns is ignored. It keeps its own copy
    // of the callable, including anything the callable captured by value.
    // A before-save hook may change the document; an after-save hook only
    // reads it, together with the joined text that will be saved.
    using BeforeSave = std::function<void(Document& document)>;
    using AfterSave = std::function<void(const Document& document, const std::string& text)>;

    // Throw std::invalid_argument for an empty hook, and std::logic_error
    // if called from a hook while save is running.
    // The hook is taken by value and moved into the list.
    void before_save(BeforeSave hook);
    void after_save(AfterSave hook);

    // Runs the before-save hooks on a copy of the document, joins its
    // lines, runs the after-save hooks, and returns the saved text.
    // Throws std::logic_error if called from one of its own hooks.
    std::string save(Document document);

private:
    // Throws std::logic_error, naming `function`, if save is running.
    void refuse_while_saving(const char* function) const;

    std::vector<BeforeSave> before_;
    std::vector<AfterSave> after_;
    bool saving_ = false;  // the hook vectors must not change while they run
};
// [/snippet:editor]
