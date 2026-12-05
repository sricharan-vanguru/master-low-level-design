#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "edit_command.hpp"

// [snippet:commands]
// Inserts `text` at `pos`. Everything undo needs is known when the command
// is created: undo erases text_.size() characters at the same position.
// `override` asks the compiler to check that each function really replaces
// a virtual function of EditCommand.
class InsertText final : public EditCommand {
public:
    InsertText(std::size_t pos, std::string text) : pos_{pos}, text_{std::move(text)} {}

    void apply(TextBuffer& buffer) override;
    void undo(TextBuffer& buffer) override;
    std::string describe() const override;

private:
    std::size_t pos_;
    std::string text_;  // what to insert; also what to erase on undo
};

// Erases `count` characters at `pos`. Which characters they are is known
// only when apply runs, so apply stores them in erased_ and undo inserts
// them back at `pos`.
class EraseText final : public EditCommand {
public:
    EraseText(std::size_t pos, std::size_t count) : pos_{pos}, count_{count} {}

    void apply(TextBuffer& buffer) override;
    void undo(TextBuffer& buffer) override;
    std::string describe() const override;

private:
    std::size_t pos_;
    std::size_t count_;
    std::string erased_;  // filled in by apply: undo needs it back
};

// Several edits that apply, and undo, as one step.
// A group is itself an EditCommand, so the editor treats it like any other
// edit. It owns its edits through std::unique_ptr (one owner each; they are
// destroyed with the group). apply runs them in order and is all or
// nothing; undo runs their undos newest first.
class EditGroup final : public EditCommand {
public:
    // Takes the vector by value: the caller std::moves its edits in.
    // Throws std::invalid_argument if any of the pointers is null.
    EditGroup(std::string description, std::vector<std::unique_ptr<EditCommand>> edits);

    void apply(TextBuffer& buffer) override;
    void undo(TextBuffer& buffer) override;
    std::string describe() const override { return description_; }

private:
    std::string description_;
    std::vector<std::unique_ptr<EditCommand>> edits_;  // applied in order
};

// Builds one group that replaces every `from` in `text` with `to`.
// It only builds the group; nothing is changed until the group is applied,
// and it must be applied to this same text, because the positions were
// found in it. Throws std::invalid_argument if `from` is empty.
std::unique_ptr<EditCommand> replace_all(std::string_view text, std::string_view from,
                                         std::string_view to);
// [/snippet:commands]
