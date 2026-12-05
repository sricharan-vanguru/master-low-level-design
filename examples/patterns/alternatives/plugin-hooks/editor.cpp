#include "editor.hpp"

#include <stdexcept>
#include <utility>

// [snippet:editor-impl]
// Adds a before-save hook to the end of the list. Checks come first, so a
// refused hook leaves the list unchanged.
void Editor::before_save(BeforeSave hook) {
    refuse_while_saving("before_save");
    // An empty std::function (for example, one made from nullptr) holds no
    // callable and converts to false; calling it would throw
    // std::bad_function_call, so it is refused here instead.
    if (!hook) {
        throw std::invalid_argument{"before_save: empty hook"};
    }
    // std::move hands the callable to the vector without copying it.
    before_.push_back(std::move(hook));
}

// The same, for the after-save list.
void Editor::after_save(AfterSave hook) {
    refuse_while_saving("after_save");
    if (!hook) {
        throw std::invalid_argument{"after_save: empty hook"};
    }
    after_.push_back(std::move(hook));
}

// `document` is a copy (taken by value), so the hooks change only this
// copy; the caller's document is left as it was.
std::string Editor::save(Document document) {
    refuse_while_saving("save");  // a hook calling save again is refused too
    saving_ = true;
    // Clears the flag however save ends, even if a hook throws.
    // A small struct defined right here: it holds a reference to saving_,
    // and its destructor sets it back to false. `reset` is a local object,
    // so its destructor runs when save returns or when an exception leaves
    // it (RAII: the cleanup is tied to an object's lifetime).
    struct Reset {
        bool& flag;
        ~Reset() { flag = false; }
    } const reset{saving_};

    // Each hook in the order it was added; each sees the changes of the
    // ones before it.
    for (const BeforeSave& hook : before_) {
        hook(document);
    }
    std::string text = joined(document);  // every line followed by '\n'
    for (const AfterSave& hook : after_) {
        hook(document, text);
    }
    return text;
}

// The guard every public function calls first. While saving_ is true, a
// hook that calls before_save, after_save, or save on this editor gets an
// exception instead of changing a list that is being looped over.
void Editor::refuse_while_saving(const char* function) const {
    if (saving_) {
        // std::string{function} turns the character pointer into a
        // std::string, so + can join the two parts of the message.
        throw std::logic_error{std::string{function} + ": not allowed from a hook during save"};
    }
}
// [/snippet:editor-impl]
