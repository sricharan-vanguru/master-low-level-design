#include "before.hpp"

#include <stdexcept>
#include <string_view>
#include <utility>

namespace before {
namespace {
std::string_view name(Status status) {
    switch (status) {
        case Status::draft: return "draft";
        case Status::in_review: return "in review";
        case Status::published: return "published";
        case Status::archived: return "archived";
    }
    return "unknown";
}

[[noreturn]] void refuse(std::string_view event, Status status) {
    throw std::logic_error{"cannot " + std::string{event} + " while " + std::string{name(status)}};
}
}  // namespace

Document::Document(std::string title, std::string author, std::string content)
    : data_{std::move(title), std::move(author), std::move(content)} {
    if (data_.title.empty() || data_.author.empty()) {
        throw std::invalid_argument{"a document needs a title and an author"};
    }
}

void Document::edit(std::string content) {
    if (status_ != Status::draft) {
        refuse("edit", status_);
    }
    data_.content = std::move(content);
}

void Document::submit() {
    if (status_ != Status::draft) {
        refuse("submit", status_);
    }
    if (data_.content.empty()) {
        throw std::logic_error{"cannot submit an empty document"};
    }
    feedback_.clear();
    status_ = Status::in_review;
}

// [snippet:before-review]
// Records one reviewer's approval, and publishes the document once
// required_approvals (2) different reviewers have approved. Only allowed
// in review. Throws std::invalid_argument if the reviewer is the author or
// has already approved; refuse() throws std::logic_error in other stages.
void Document::approve(const std::string& reviewer) {
    // A switch with one case per Status and no `default`, so the compiler
    // (with -Wswitch) warns here if a new Status is added and forgotten.
    switch (status_) {
        case Status::in_review:
            if (reviewer == data_.author) {
                throw std::invalid_argument{"authors cannot approve their own document"};
            }
            // insert returns a pair: an iterator to the element, and a bool
            // that is true only if the name was not already in the set. So
            // `.second` false means "this reviewer already approved". The
            // set counts approvals from earlier reviews too, because
            // nothing ever empties it (see reject below).
            if (!approved_by_.insert(reviewer).second) {
                throw std::invalid_argument{reviewer + " already approved"};
            }
            if (approved_by_.size() >= required_approvals) {
                ++data_.version;
                status_ = Status::published;
            }
            return;
        // Three case labels in a row share one body. refuse() always throws
        // (it is marked [[noreturn]]), so control never falls off the end.
        case Status::draft:
        case Status::published:
        case Status::archived:
            refuse("approve", status_);
    }
}

// Sends the document back to draft with the reviewer's reason. Only
// allowed in review, and not by the author.
void Document::reject(const std::string& reviewer, std::string reason) {
    switch (status_) {
        case Status::in_review:
            if (reviewer == data_.author) {
                throw std::invalid_argument{"authors cannot reject their own document"};
            }
            feedback_ = std::move(reason);
            // THE BUG: approved_by_ is left as it is, so the next review
            // starts with this review's approvals already counted.
            status_ = Status::draft;  // approved_by_ is not cleared
            return;
        case Status::draft:
        case Status::published:
        case Status::archived:
            refuse("reject", status_);
    }
}
// [/snippet:before-review]

void Document::revise() {
    if (status_ != Status::published) {
        refuse("revise", status_);
    }
    status_ = Status::draft;
}

void Document::archive() {
    if (status_ != Status::draft && status_ != Status::published) {
        refuse("archive", status_);
    }
    status_ = Status::archived;
}

std::string Document::describe() const {
    switch (status_) {
        case Status::draft:
            return feedback_.empty() ? "draft" : "draft (returned: " + feedback_ + ")";
        case Status::in_review:
            return "in review (" + std::to_string(approved_by_.size()) + " of " +
                   std::to_string(required_approvals) + " approvals)";
        case Status::published:
        case Status::archived:
            return std::string{name(status_)};
    }
    return "unknown";
}

}  // namespace before
