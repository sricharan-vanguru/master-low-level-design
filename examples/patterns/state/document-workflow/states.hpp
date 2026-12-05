#pragma once

#include <memory>
#include <set>
#include <string>
#include <string_view>

#include "document_state.hpp"

// [snippet:states]
// The four concrete states. Each is `final` (nothing derives from it),
// overrides only the events that stage allows, and holds only its own
// data. `override` asks the compiler to check that each function really
// replaces a virtual function of DocumentState.

// Being written. Allows edit, submit, and archive. A draft that a reviewer
// sent back carries the reason; a new one has none.
class Draft final : public DocumentState {
public:
    // `= {}` makes the feedback optional: Draft{} has an empty reason.
    // explicit: a string never silently becomes a Draft.
    explicit Draft(std::string feedback = {}) : feedback_{std::move(feedback)} {}

    std::string_view name() const override { return "draft"; }
    std::string describe() const override;

    std::unique_ptr<DocumentState> edit(DocumentData& doc, std::string content) override;
    std::unique_ptr<DocumentState> submit(DocumentData& doc) override;
    std::unique_ptr<DocumentState> archive(DocumentData& doc) override;

private:
    std::string feedback_;  // why a reviewer sent it back; empty if none
};

// Waiting for approvals. Allows approve and reject. Its approvals live and
// die with this object, so each review starts with none.
class InReview final : public DocumentState {
public:
    std::string_view name() const override { return "in review"; }
    std::string describe() const override;

    std::unique_ptr<DocumentState> approve(DocumentData& doc,
                                           const std::string& reviewer) override;
    std::unique_ptr<DocumentState> reject(DocumentData& doc, const std::string& reviewer,
                                          std::string reason) override;

private:
    std::set<std::string> approved_by_;  // starts empty in every review
};

// Live. Allows revise (back to a new draft) and archive.
class Published final : public DocumentState {
public:
    std::string_view name() const override { return "published"; }

    std::unique_ptr<DocumentState> revise(DocumentData& doc) override;
    std::unique_ptr<DocumentState> archive(DocumentData& doc) override;
};

// Finished. Allows nothing.
class Archived final : public DocumentState {
public:
    std::string_view name() const override { return "archived"; }
    // Every event is refused: the defaults do that.
};
// [/snippet:states]
