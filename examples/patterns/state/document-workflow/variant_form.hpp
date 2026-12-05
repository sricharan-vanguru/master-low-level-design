#pragma once

#include <set>
#include <string>
#include <string_view>
#include <variant>

#include "document_data.hpp"

namespace var {

// [snippet:variant-states]
// Each state is a plain value holding only the data that stage needs.
struct Draft {
    std::string feedback;  // why a reviewer sent it back; empty if none
};
struct InReview {
    std::set<std::string> approved_by;
};
struct Published {};  // no data of its own
struct Archived {};

// A State holds exactly one of the four structs at a time, and knows which.
// Assigning a different struct destroys the old one first, with its data.
// `using` gives the long type a short name.
using State = std::variant<Draft, InReview, Published, Archived>;
// [/snippet:variant-states]

// [snippet:variant-context]
// The same public events as the state-object Document. The rules for each
// event are written inside the event, which checks which struct state_
// holds. The document is copyable for free: every member is a value.
class Document final {
public:
    Document(std::string title, std::string author, std::string content);

    void edit(std::string content);
    void submit();
    void approve(const std::string& reviewer);
    void reject(const std::string& reviewer, std::string reason);
    void revise();
    void archive();

    std::string_view status() const;
    std::string describe() const;
    int version() const { return data_.version; }

private:
    [[noreturn]] void refuse(std::string_view event) const;

    DocumentData data_;
    State state_ = Draft{};  // every document starts as a draft with no feedback
};
// [/snippet:variant-context]

}  // namespace var
