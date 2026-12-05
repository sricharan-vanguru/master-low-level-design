#include "states.hpp"

#include <stdexcept>
#include <utility>

// [snippet:draft-impl]
// "draft", or "draft (returned: <reason>)" if a reviewer sent it back.
std::string Draft::describe() const {
    return feedback_.empty() ? "draft" : "draft (returned: " + feedback_ + ")";
}

// Editing changes the shared data, not the stage. `content` was passed by
// value, so it is moved into the document instead of copied again.
std::unique_ptr<DocumentState> Draft::edit(DocumentData& doc, std::string content) {
    doc.content = std::move(content);
    return nullptr;  // still a draft
}

// Moves to review, unless there is nothing to review. The unique_ptr to an
// InReview converts to a unique_ptr to its base, DocumentState. This Draft
// (and its feedback) is destroyed later, when the Document replaces it.
std::unique_ptr<DocumentState> Draft::submit(DocumentData& doc) {
    if (doc.content.empty()) {
        throw std::logic_error{"cannot submit an empty document"};
    }
    return std::make_unique<InReview>();  // a fresh review: no approvals yet
}

// The data is not needed, so the parameter has no name.
std::unique_ptr<DocumentState> Draft::archive(DocumentData&) {
    return std::make_unique<Archived>();
}
// [/snippet:draft-impl]

// [snippet:review-impl]
std::string InReview::describe() const {
    return "in review (" + std::to_string(approved_by_.size()) + " of " +
           std::to_string(required_approvals) + " approvals)";
}

// Adds one approval, or, if it is the last one needed, moves to Published
// and raises the version. Throws std::invalid_argument for the author or a
// repeat reviewer. Every check comes before any change, so a refused
// approval changes nothing.
std::unique_ptr<DocumentState> InReview::approve(DocumentData& doc,
                                                 const std::string& reviewer) {
    if (reviewer == doc.author) {
        throw std::invalid_argument{"authors cannot approve their own document"};
    }
    if (approved_by_.contains(reviewer)) {  // contains (C++20): is the name in the set?
        throw std::invalid_argument{reviewer + " already approved"};
    }
    // "Counting this one, are we still short?" With 2 required: the first
    // approval gives 0 + 1 < 2, so stay; the second gives 1 + 1 < 2, false.
    if (approved_by_.size() + 1 < required_approvals) {
        approved_by_.insert(reviewer);
        return nullptr;  // still in review
    }
    // The last approval: this state is about to be replaced, so the name
    // is not recorded. Allocate first: if it throws, nothing has changed.
    auto next = std::make_unique<Published>();
    ++doc.version;
    return next;
}

// Back to a draft that carries the reason. The approvals are not copied
// anywhere: they are destroyed with this InReview when the Document moves on.
std::unique_ptr<DocumentState> InReview::reject(DocumentData& doc, const std::string& reviewer,
                                                std::string reason) {
    if (reviewer == doc.author) {
        throw std::invalid_argument{"authors cannot reject their own document"};
    }
    return std::make_unique<Draft>(std::move(reason));
}
// [/snippet:review-impl]

std::unique_ptr<DocumentState> Published::revise(DocumentData&) {
    return std::make_unique<Draft>();
}

std::unique_ptr<DocumentState> Published::archive(DocumentData&) {
    return std::make_unique<Archived>();
}
