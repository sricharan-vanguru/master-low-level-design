#pragma once

#include <set>
#include <string>

#include "document_data.hpp"

namespace before {

// [snippet:before]
// The four stages of review, as plain names with no data of their own.
enum class Status { draft, in_review, published, archived };

// The first design: one class holds the stage as an enum, and every event
// checks it (with an if or a switch) before acting. Refused events throw
// std::logic_error ("cannot approve while draft"). `final`: no class may
// derive from this one.
class Document final {
public:
    // Throws std::invalid_argument if the title or author is empty.
    Document(std::string title, std::string author, std::string content);

    void edit(std::string content);
    void submit();
    void approve(const std::string& reviewer);
    void reject(const std::string& reviewer, std::string reason);
    void revise();
    void archive();

    std::string describe() const;
    int version() const { return data_.version; }

private:
    DocumentData data_;
    Status status_ = Status::draft;  // every document starts as a draft
    // The weak spot: these two members exist in EVERY stage, so each
    // transition must remember to reset the one that stops applying.
    std::set<std::string> approved_by_;  // meaningful only while in_review
    std::string feedback_;               // meaningful only while draft
};
// [/snippet:before]

}  // namespace before
