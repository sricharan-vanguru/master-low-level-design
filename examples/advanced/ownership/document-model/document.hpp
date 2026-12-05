#pragma once

#include <compare>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace doc {

// [snippet:id]
// Names a paragraph without pointing at it. An id stays meaningful after
// the paragraph is deleted: looking it up then finds nothing.
// It is a struct around the number, not a bare std::uint64_t, so that a
// paragraph id cannot be mixed up with a count or an index by mistake.
struct ParagraphId {
    std::uint64_t value = 0;  // 0 is never issued: the Document starts at 1
    // "= default" asks the compiler to write ==, !=, <, and the rest by
    // comparing `value`. The < is what lets an id be a std::map key.
    auto operator<=>(const ParagraphId&) const = default;
};
// [/snippet:id]

class Section;
class Document;

// [snippet:paragraph]
// One paragraph of text. It is always created, owned, and destroyed on
// the heap through a Section's unique_ptr, so its address never changes
// while it exists. Outside code can only read it; every change goes
// through Document.
class Paragraph {
public:
    // "= delete" forbids copying. With the copy constructor deleted, the
    // compiler does not declare a move constructor either, so a Paragraph
    // cannot be copied or moved at all: the one object stays where it is.
    Paragraph(const Paragraph&) = delete;
    Paragraph& operator=(const Paragraph&) = delete;

    ParagraphId id() const noexcept { return id_; }
    const std::string& text() const noexcept { return text_; }
    // The section this paragraph is in. Never null: only Document creates
    // and moves paragraphs, and it keeps this pointer up to date.
    const Section& section() const noexcept { return *section_; }
    // The paragraph this one links to, by id, or std::nullopt if none.
    std::optional<ParagraphId> link() const noexcept { return link_; }

private:
    // `friend` lets Document use the private parts below, including this
    // private constructor; no other code can create a Paragraph.
    friend class Document;
    Paragraph(ParagraphId id, std::string text, Section& section);

    ParagraphId id_;
    std::string text_;
    Section* section_;                  // refers to the owner; does not own it
    std::optional<ParagraphId> link_;   // refers to another paragraph by id
};
// [/snippet:paragraph]

// [snippet:section]
// A titled list of paragraphs, in order. It owns its paragraphs, and like
// Paragraph it cannot be copied or moved and only Document can change it.
class Section {
public:
    Section(const Section&) = delete;
    Section& operator=(const Section&) = delete;

    const std::string& title() const noexcept { return title_; }
    std::size_t paragraph_count() const noexcept { return paragraphs_.size(); }
    // at() throws std::out_of_range for a bad index; the * then turns the
    // unique_ptr into a reference to the Paragraph it owns (a borrow).
    const Paragraph& paragraph(std::size_t index) const { return *paragraphs_.at(index); }

private:
    friend class Document;
    // The title is taken by value and moved in: at most one copy is made,
    // and none when the caller passes a temporary or std::move.
    explicit Section(std::string title) : title_(std::move(title)) {}

    std::string title_;
    // Owns, in order. Each paragraph is a separate heap object; when the
    // vector grows or an element is erased, only these pointers move.
    std::vector<std::unique_ptr<Paragraph>> paragraphs_;   // owns, in order
};
// [/snippet:section]

struct Comment {
    ParagraphId on;
    std::string text;
};

// [snippet:document]
// Owns every section, paragraph, and comment. All changes go through it.
//
// References returned by section(), Section::paragraph(), and find(), and
// any reference obtained through them (title(), text(), section()), are
// borrowed: they stay valid until the next call to a non-const member
// function of this Document. Moving the Document keeps them valid;
// destroying it or assigning to it ends them. Keep a ParagraphId to refer
// to a paragraph for longer.
class Document {
public:
    Document() = default;
    // No copying: a copy would have to rebuild every back-pointer and index
    // entry to point into the copy, and this class does not offer that.
    Document(const Document&) = delete;
    Document& operator=(const Document&) = delete;
    // Moving is allowed and cheap: the vectors and map hand over their
    // heap storage, and the sections and paragraphs stay where they are.
    Document(Document&&) = default;
    Document& operator=(Document&&) = default;

    // The changes. Sections are named by position (0 is the first);
    // paragraphs by id. A bad position throws std::out_of_range; an id
    // with no live paragraph throws std::invalid_argument.
    void add_section(std::string title);
    // Adds at the end of the section, and returns the new paragraph's id.
    ParagraphId add_paragraph(std::size_t section, std::string text);
    // Moves to the end of another section; the same section is refused.
    void move_paragraph(ParagraphId id, std::size_t to_section);
    void remove_paragraph(ParagraphId id);
    // Removes the section and every paragraph in it.
    void remove_section(std::size_t section);
    // Both must exist now, and differ; the target may be deleted later.
    void link(ParagraphId from, ParagraphId to);
    void comment(ParagraphId on, std::string text);

    std::size_t section_count() const noexcept { return sections_.size(); }
    const Section& section(std::size_t index) const { return *sections_.at(index); }
    // The live paragraph with this id, or nullptr if there is none.
    const Paragraph* find(ParagraphId id) const noexcept;
    // "2.1" for the first paragraph of the second section; empty if the
    // paragraph has been deleted.
    std::optional<std::string> number(ParagraphId id) const;
    std::string render() const;

private:
    // Like find(), but for changes: throws std::invalid_argument instead
    // of returning null, and gives a non-const paragraph.
    Paragraph& existing(ParagraphId id);

    std::vector<std::unique_ptr<Section>> sections_;   // owns, in order
    // Every live paragraph's id and address, so find() need not search
    // every section. Raw pointers that do not own; Document removes an
    // entry before it destroys the paragraph.
    std::map<ParagraphId, Paragraph*> index_;           // refers; kept in step
    std::vector<Comment> comments_;                     // owns (values)
    std::uint64_t next_id_ = 1;  // only counts up, so an id is never reused
};
// [/snippet:document]

}  // namespace doc
