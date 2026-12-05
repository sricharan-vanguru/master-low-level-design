#pragma once

#include <memory>
#include <string>
#include <string_view>

#include "document_data.hpp"
#include "document_state.hpp"

// [snippet:context]
// The document readers and reviewers use. It forwards every event to its
// current state and moves to the state the event returns.
// It owns the shared data by value, and the current state through a
// std::unique_ptr, so the state is freed automatically when replaced.
class Document final {
public:
    // Starts as a Draft. Throws std::invalid_argument if the title or the
    // author is empty.
    Document(std::string title, std::string author, std::string content);

    // Each event throws whatever the current state throws: std::logic_error
    // if the stage does not allow it (or, for submit, if the content is
    // empty), std::invalid_argument for a bad reviewer.

    void edit(std::string content);
    void submit();
    void approve(const std::string& reviewer);
    void reject(const std::string& reviewer, std::string reason);
    void revise();
    void archive();

    // Every name() returns a string literal, which lives for the whole
    // program, so this view stays valid even after the state changes.
    std::string_view status() const { return state_->name(); }
    std::string describe() const { return state_->describe(); }
    int version() const { return data_.version; }
    const DocumentData& data() const { return data_; }

private:
    void move_to(std::unique_ptr<DocumentState> next);  // stays put if null

    DocumentData data_;
    // Never null while the document is in use. (A moved-from Document has
    // a null state_; it may only be destroyed or assigned to.)
    std::unique_ptr<DocumentState> state_;  // never null
};
// [/snippet:context]
