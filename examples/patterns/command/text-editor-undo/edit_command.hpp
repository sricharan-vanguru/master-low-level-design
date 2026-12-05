#pragma once

#include <string>

#include "text_buffer.hpp"

// [snippet:command]
// One edit, as an object that can be applied, undone, and described.
// This is the Command interface: an abstract base class (every function is
// `= 0`, "pure virtual", so it has no body here and no EditCommand can be
// created on its own). Each kind of edit is a class derived from it, and
// the editor holds edits only through this interface, so it never needs to
// know which kind it has.
class EditCommand {
public:
    // Virtual, so deleting a derived command through an EditCommand pointer
    // (as std::unique_ptr<EditCommand> does) runs the derived destructor too.
    virtual ~EditCommand() = default;

    // Makes the edit. If it throws, the buffer is unchanged.
    virtual void apply(TextBuffer& buffer) = 0;
    // Reverses the edit. Call only after apply succeeded, on the same text.
    virtual void undo(TextBuffer& buffer) = 0;
    // For the history list, e.g. insert "Hello" at 0.
    virtual std::string describe() const = 0;

protected:
    // Protected: only derived classes can use these. Copying through two
    // EditCommand references would copy only the base part ("slicing"), so
    // outsiders are not allowed to; the derived classes stay copyable.
    EditCommand() = default;
    EditCommand(const EditCommand&) = default;
    EditCommand& operator=(const EditCommand&) = default;
};
// [/snippet:command]
