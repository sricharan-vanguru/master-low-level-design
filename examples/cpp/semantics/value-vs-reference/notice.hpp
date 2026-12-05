// CPP-03 example: slicing. Copying a derived object into a base-class value
// keeps only the base part.
//
// Ownership: plain values. Thread safety: none.
#pragma once

#include <string>

namespace lld::semantics {

// [snippet:notice]
// A base class: a general notice to a library member.
class Notice {
public:
    // A virtual destructor, so deleting an OverdueNotice through a Notice
    // pointer runs the right destructor (the inheritance lesson explains
    // why). `= default` means "the usual, generated body".
    virtual ~Notice() = default;
    // `virtual` means: when text() is called through a Notice& or Notice*,
    // run the version that belongs to the object's real type.
    [[nodiscard]] virtual std::string text() const { return "Library notice"; }
};

// `: public Notice` makes OverdueNotice a kind of Notice: it has
// everything a Notice has, and a Notice& or Notice* can refer to one.
class OverdueNotice : public Notice {
public:
    // `override` says "this replaces Notice::text"; the compiler checks
    // that there really is a virtual text() with the same signature to replace.
    [[nodiscard]] std::string text() const override { return "Your loan is overdue"; }
};

// Takes a copy of the Notice part only: an OverdueNotice is sliced.
// The parameter is a Notice object, with room for a Notice and no more.
// Passing an OverdueNotice copies only its Notice part into it, so inside,
// `notice` really is a plain Notice, and text() runs Notice::text().
inline std::string describe_copy(Notice notice) { return notice.text(); }

// Refers to the caller's object, whatever its exact type.
// Nothing is copied: `notice` is another name for the caller's
// OverdueNotice, so the virtual call reaches OverdueNotice::text().
inline std::string describe(const Notice& notice) { return notice.text(); }
// [/snippet:notice]

}  // namespace lld::semantics
