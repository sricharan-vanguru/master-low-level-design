#include "document.hpp"

#include <stdexcept>
#include <utility>

#include "states.hpp"

// [snippet:context-impl]
// Members are built in the order they are declared: data_, then state_.
// If the check below throws, both are destroyed again, so nothing leaks.
Document::Document(std::string title, std::string author, std::string content)
    : data_{std::move(title), std::move(author), std::move(content)},
      state_{std::make_unique<Draft>()} {
    if (data_.title.empty() || data_.author.empty()) {
        throw std::invalid_argument{"a document needs a title and an author"};
    }
}

// Every event has the same shape. state_->edit(...) is a virtual call, so
// it runs the CURRENT state's version (Draft::edit, or the refusing
// default). Its result goes to move_to. If the state throws, move_to is
// never reached, and the document keeps its state.
void Document::edit(std::string content) { move_to(state_->edit(data_, std::move(content))); }
void Document::submit() { move_to(state_->submit(data_)); }
void Document::approve(const std::string& reviewer) {
    move_to(state_->approve(data_, reviewer));
}
void Document::reject(const std::string& reviewer, std::string reason) {
    move_to(state_->reject(data_, reviewer, std::move(reason)));
}
void Document::revise() { move_to(state_->revise(data_)); }
void Document::archive() { move_to(state_->archive(data_)); }

// The state's function has already returned, so replacing (and so
// destroying) the old state here is safe.
// `next` arrives by value: this function now owns the new state. An empty
// pointer means "stay". Otherwise, assigning to state_ deletes the old
// state and takes ownership of the new one.
void Document::move_to(std::unique_ptr<DocumentState> next) {
    if (next) {
        state_ = std::move(next);
    }
}
// [/snippet:context-impl]
