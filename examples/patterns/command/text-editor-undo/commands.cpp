#include "commands.hpp"

#include <stdexcept>
#include <utility>

// [snippet:commands-impl]
// Each apply and undo is one line: the command forwards the work to the
// buffer it is given. If the buffer throws, the exception passes straight on to
// the caller and nothing has changed.
void InsertText::apply(TextBuffer& buffer) { buffer.insert(pos_, text_); }
// Erase exactly the characters apply put in: the same position, and as many
// as text_ holds. The removed text that erase returns is not needed.
void InsertText::undo(TextBuffer& buffer) { buffer.erase(pos_, text_.size()); }
// \" is a double quote inside a string literal, so this gives, for example,
// insert "Hello" at 0. std::to_string turns the number into text.
std::string InsertText::describe() const {
    return "insert \"" + text_ + "\" at " + std::to_string(pos_);
}

// buffer.erase runs first; erased_ is assigned only if it returned, so a
// refused erase leaves the command as it was.
void EraseText::apply(TextBuffer& buffer) { erased_ = buffer.erase(pos_, count_); }
// Put the saved characters back where they came from.
void EraseText::undo(TextBuffer& buffer) { buffer.insert(pos_, erased_); }
// Uses erased_, so it reads well only after apply: before, it says erase "" at 5.
std::string EraseText::describe() const {
    return "erase \"" + erased_ + "\" at " + std::to_string(pos_);
}
// [/snippet:commands-impl]

EditGroup::EditGroup(std::string description, std::vector<std::unique_ptr<EditCommand>> edits)
    : description_{std::move(description)}, edits_{std::move(edits)} {
    for (const auto& edit : edits_) {
        if (!edit) {
            throw std::invalid_argument{"an edit group cannot hold a null edit"};
        }
    }
}

// [snippet:group-impl]
// All or nothing: if one edit fails, the ones already made are undone,
// newest first, and the error is passed on.
void EditGroup::apply(TextBuffer& buffer) {
    // How many edits have succeeded so far. It is declared outside the try
    // block so the catch block can still read it.
    std::size_t applied = 0;
    try {
        // The loop's counter is `applied` itself (the empty first part of
        // the for means "already set up"). When edit number `applied`
        // throws, the ++ does not run, so `applied` is exactly the number
        // of edits that succeeded: 0 to applied - 1.
        for (; applied < edits_.size(); ++applied) {
            edits_[applied]->apply(buffer);
        }
    } catch (...) {  // `...` catches an exception of any type
        // --applied lowers the count first and then uses it as the index,
        // so this undoes edits applied - 1, then applied - 2, ... down to 0:
        // newest first. The edit that threw changed nothing (apply promises
        // that), so it is skipped.
        while (applied > 0) {
            edits_[--applied]->undo(buffer);
        }
        // A bare `throw;` rethrows the same exception, so the caller still
        // learns why the group failed.
        throw;
    }
}

// Undo every edit, last to first. rbegin() and rend() are reverse
// iterators: ++ moves them from the back of the vector towards the front.
void EditGroup::undo(TextBuffer& buffer) {
    for (auto edit = edits_.rbegin(); edit != edits_.rend(); ++edit) {
        // *edit is the std::unique_ptr in the vector; -> calls through it.
        (*edit)->undo(buffer);
    }
}

std::unique_ptr<EditCommand> replace_all(std::string_view text, std::string_view from,
                                         std::string_view to) {
    // An empty `from` would match everywhere, and the search below would
    // never move forward.
    if (from.empty()) {
        throw std::invalid_argument{"cannot replace an empty string"};
    }
    // Step 1: find the start of every match, left to right. find returns
    // std::string_view::npos ("no position") when there is no more match.
    // Each new search starts just after the previous match, so matches
    // never overlap: in "aaa", "aa" is found once, at 0.
    std::vector<std::size_t> found;
    for (auto pos = text.find(from); pos != std::string_view::npos;
         pos = text.find(from, pos + from.size())) {
        found.push_back(pos);
    }
    // Work from the last match back, so earlier positions stay correct.
    // Step 2: for each match, last first, an erase of the old word followed
    // by an insert of the new one at the same position. The reverse
    // iterators visit `found` from its back; *pos is one match position.
    // std::string{to} makes the owned copy that InsertText keeps.
    std::vector<std::unique_ptr<EditCommand>> edits;
    for (auto pos = found.rbegin(); pos != found.rend(); ++pos) {
        edits.push_back(std::make_unique<EraseText>(*pos, from.size()));
        edits.push_back(std::make_unique<InsertText>(*pos, std::string{to}));
    }
    // Step 3: wrap the edits in one group, with a label that ends with the
    // number of matches, such as replace "team" with "crew" (2). The edits
    // are moved in, so the group becomes their only owner. The returned
    // std::unique_ptr<EditGroup> converts to std::unique_ptr<EditCommand>.
    return std::make_unique<EditGroup>("replace \"" + std::string{from} + "\" with \"" +
                                           std::string{to} + "\" (" +
                                           std::to_string(found.size()) + ")",
                                       std::move(edits));
}
// [/snippet:group-impl]
