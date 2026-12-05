#pragma once

#include <memory>
#include <string>
#include <string_view>

#include "document_data.hpp"

// [snippet:state]
// One stage of a document's review. Each event returns the next state,
// or nullptr to stay in this one. By default an event is refused; each
// state overrides only the events it allows.
// Every event takes the shared DocumentData by reference (the state reads
// and changes it during the call, but keeps no pointer to it) and returns
// a std::unique_ptr: ownership of a brand-new state object, handed to the
// caller, or an empty pointer for "no change of stage".
class DocumentState {
public:
    // virtual, so that destroying a state through a DocumentState pointer
    // (as std::unique_ptr<DocumentState> does) runs the real state's
    // destructor and frees its data, such as InReview's approvals.
    virtual ~DocumentState() = default;

    // `= 0` makes name() pure virtual: every concrete state must say what
    // it is called. describe() has a default (just the name), which states
    // with extra data override.
    virtual std::string_view name() const = 0;
    virtual std::string describe() const { return std::string{name()}; }

    virtual std::unique_ptr<DocumentState> edit(DocumentData& doc, std::string content);
    virtual std::unique_ptr<DocumentState> submit(DocumentData& doc);
    virtual std::unique_ptr<DocumentState> approve(DocumentData& doc,
                                                   const std::string& reviewer);
    virtual std::unique_ptr<DocumentState> reject(DocumentData& doc,
                                                  const std::string& reviewer,
                                                  std::string reason);
    virtual std::unique_ptr<DocumentState> revise(DocumentData& doc);
    virtual std::unique_ptr<DocumentState> archive(DocumentData& doc);

protected:
    // protected: only derived states may construct or copy the base part.
    // Outside code cannot assign one DocumentState& to another, which would
    // copy only the base part (slicing).
    DocumentState() = default;
    DocumentState(const DocumentState&) = default;
    DocumentState& operator=(const DocumentState&) = default;

    // Throws std::logic_error: "cannot <event> while <name>".
    // [[noreturn]] tells the compiler it never returns normally (it always
    // throws), so a function that ends by calling it needs no return.
    [[noreturn]] void refuse(std::string_view event) const;
};
// [/snippet:state]
