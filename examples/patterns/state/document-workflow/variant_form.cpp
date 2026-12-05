#include "variant_form.hpp"

#include <stdexcept>
#include <utility>

namespace var {
namespace {
// One overload per state; std::visit picks the right one.
std::string_view name_of(const Draft&) { return "draft"; }
std::string_view name_of(const InReview&) { return "in review"; }
std::string_view name_of(const Published&) { return "published"; }
std::string_view name_of(const Archived&) { return "archived"; }
}  // namespace

Document::Document(std::string title, std::string author, std::string content)
    : data_{std::move(title), std::move(author), std::move(content)} {
    if (data_.title.empty() || data_.author.empty()) {
        throw std::invalid_argument{"a document needs a title and an author"};
    }
}

std::string_view Document::status() const {
    return std::visit([](const auto& state) { return name_of(state); }, state_);
}

void Document::refuse(std::string_view event) const {
    throw std::logic_error{"cannot " + std::string{event} + " while " + std::string{status()}};
}

void Document::edit(std::string content) {
    if (!std::holds_alternative<Draft>(state_)) {
        refuse("edit");
    }
    data_.content = std::move(content);
}

void Document::submit() {
    if (!std::holds_alternative<Draft>(state_)) {
        refuse("submit");
    }
    if (data_.content.empty()) {
        throw std::logic_error{"cannot submit an empty document"};
    }
    state_ = InReview{};  // destroys the Draft, and its feedback, here
}

// [snippet:variant-approve]
// The same rules as InReview::approve, written in the document. Throws
// std::logic_error unless in review, and std::invalid_argument for the
// author or a repeat reviewer.
void Document::approve(const std::string& reviewer) {
    // A pointer to the InReview inside state_, or nullptr if state_ holds
    // a different struct. Note the & : get_if takes the variant's address.
    auto* review = std::get_if<InReview>(&state_);
    if (review == nullptr) {
        refuse("approve");
    }
    if (reviewer == data_.author) {
        throw std::invalid_argument{"authors cannot approve their own document"};
    }
    // insert returns a pair; .second is false if the name was already in
    // the set. Either way, nothing else has changed yet.
    if (!review->approved_by.insert(reviewer).second) {
        throw std::invalid_argument{reviewer + " already approved"};
    }
    if (review->approved_by.size() >= required_approvals) {
        ++data_.version;
        state_ = Published{};  // `review` now points at a destroyed object:
    }                          // do not use it after this line
}
// [/snippet:variant-approve]

void Document::reject(const std::string& reviewer, std::string reason) {
    if (!std::holds_alternative<InReview>(state_)) {
        refuse("reject");
    }
    if (reviewer == data_.author) {
        throw std::invalid_argument{"authors cannot reject their own document"};
    }
    state_ = Draft{std::move(reason)};
}

void Document::revise() {
    if (!std::holds_alternative<Published>(state_)) {
        refuse("revise");
    }
    state_ = Draft{};
}

void Document::archive() {
    if (!std::holds_alternative<Draft>(state_) && !std::holds_alternative<Published>(state_)) {
        refuse("archive");
    }
    state_ = Archived{};
}

// [snippet:variant-describe]
// Builds the same text as the state objects' describe(). Only the two
// stages with data need their own wording; the rest use the name.
std::string Document::describe() const {
    // An "if with an initializer": `if (setup; condition)`. `draft` exists
    // only inside this if. The condition reads "it is a Draft, and it has
    // feedback"; && stops first if draft is nullptr, so it is never used then.
    if (const auto* draft = std::get_if<Draft>(&state_); draft && !draft->feedback.empty()) {
        return "draft (returned: " + draft->feedback + ")";
    }
    // Here the pointer itself is the condition: non-null means "in review".
    if (const auto* review = std::get_if<InReview>(&state_)) {
        return "in review (" + std::to_string(review->approved_by.size()) + " of " +
               std::to_string(required_approvals) + " approvals)";
    }
    return std::string{status()};  // a draft with no feedback, published, or archived
}
// [/snippet:variant-describe]

}  // namespace var
