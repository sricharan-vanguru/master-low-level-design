#include "document.hpp"

#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace doc {

Paragraph::Paragraph(ParagraphId id, std::string text, Section& section)
    : id_(id), text_(std::move(text)), section_(&section) {}

Paragraph& Document::existing(ParagraphId id) {
    const auto found = index_.find(id);
    if (found == index_.end()) throw std::invalid_argument("no such paragraph");
    return *found->second;
}

const Paragraph* Document::find(ParagraphId id) const noexcept {
    const auto found = index_.find(id);
    return found == index_.end() ? nullptr : found->second;
}

void Document::add_section(std::string title) {
    sections_.push_back(std::unique_ptr<Section>(new Section(std::move(title))));
}

// [snippet:add]
// Creates a paragraph at the end of a section. Two things must change
// together: the index gets an entry, and the section gets the owning
// pointer. If either step fails, the document is left exactly as it was
// and the exception reaches the caller.
ParagraphId Document::add_paragraph(std::size_t section, std::string text) {
    Section& owner = *sections_.at(section);  // throws std::out_of_range for a bad section
    const ParagraphId id{next_id_};
    // `new` is used, not std::make_unique, because the constructor is
    // private: make_unique could not call it, but Document, a friend, can.
    // The unique_ptr owns the paragraph from this line on, so if anything
    // below throws, the paragraph is deleted automatically.
    std::unique_ptr<Paragraph> paragraph(new Paragraph(id, std::move(text), owner));

    // Step 1: emplace adds (id, address) to the map and returns a pair; its
    // .first is an iterator to the new entry, kept so it can be undone.
    // get() reads the address without giving up ownership.
    const auto entry = index_.emplace(id, paragraph.get()).first;
    try {
        // Step 2: hand ownership to the section. On success the vector's new
        // element owns the object and `paragraph` is left empty. If it
        // throws (no memory), push_back has no effect, so `paragraph` still
        // owns the object and deletes it when the exception leaves.
        owner.paragraphs_.push_back(std::move(paragraph));
    } catch (...) {
        index_.erase(entry);   // undo the first step, so nothing changed
        throw;                 // rethrow the same exception to the caller
    }
    // Only now, after both steps worked, is the id used up. A failed add
    // leaves next_id_ alone, which is safe because that id was never seen.
    ++next_id_;
    return id;
}
// [/snippet:add]

// [snippet:move]
// Moves a paragraph to the end of another section. The Paragraph object
// stays at the same address; only the unique_ptr that owns it moves from
// one vector to the other, and its back-pointer is updated. All checks
// come first, so a refused move changes nothing.
void Document::move_paragraph(ParagraphId id, std::size_t to_section) {
    Paragraph& paragraph = existing(id);      // throws if the id is unknown
    Section& to = *sections_.at(to_section);  // throws if the section is not there
    Section& from = *paragraph.section_;
    // Comparing addresses (&from, &to) asks "the very same section?".
    if (&from == &to) throw std::invalid_argument("the paragraph is already in that section");

    // Find the slot in `from` whose unique_ptr owns this paragraph. The
    // lambda compares each owned address with the paragraph's. It always
    // finds one, because section_ says the paragraph is in `from`.
    const auto slot = std::find_if(from.paragraphs_.begin(), from.paragraphs_.end(),
                                   [&](const auto& owned) { return owned.get() == &paragraph; });
    // If this throws (no memory), nothing has changed: a unique_ptr moves
    // without throwing, so push_back either succeeds or has no effect.
    // *slot is the unique_ptr in `from`; std::move hands its ownership to
    // the new element at the end of `to`, and leaves *slot empty (null).
    to.paragraphs_.push_back(std::move(*slot));
    // `slot` is still valid: the push_back changed a different vector.
    // erase removes the empty slot and shifts the later pointers down one.
    from.paragraphs_.erase(slot);   // only the empty unique_ptr is left there
    paragraph.section_ = &to;       // the object did not move; its owner did
}
// [/snippet:move]

// [snippet:remove]
// Deletes one paragraph. Comments and links that name it by id are left
// alone: from now on, looking the id up finds nothing.
void Document::remove_paragraph(ParagraphId id) {
    Paragraph& paragraph = existing(id);  // throws std::invalid_argument if already gone
    // The owning vector of the paragraph's section, reached through the
    // back-pointer, and the slot in it that owns this paragraph.
    auto& owned = paragraph.section_->paragraphs_;
    const auto slot = std::find_if(owned.begin(), owned.end(),
                                   [&](const auto& p) { return p.get() == &paragraph; });
    index_.erase(id);    // first remove the pointer that refers to it,
    // Erasing the unique_ptr deletes the Paragraph. After this line the
    // reference `paragraph` dangles, so nothing below may use it.
    owned.erase(slot);   // then destroy it, through its owner
}

// Deletes a section and, with it, all of its paragraphs. Every one of
// their index entries is removed first; otherwise the index would keep
// pointers to paragraphs that no longer exist.
void Document::remove_section(std::size_t section) {
    if (section >= sections_.size()) throw std::out_of_range("no such section");
    // An iterator to the section's slot: begin() plus the position.
    // Iterators step by a signed distance and `section` is unsigned, so the
    // cast makes that conversion explicit; the check above makes it safe.
    const auto slot = sections_.begin() + static_cast<std::ptrdiff_t>(section);
    // (*slot) is the section's unique_ptr; -> reaches the Section itself.
    for (const auto& paragraph : (*slot)->paragraphs_) index_.erase(paragraph->id_);
    // The section's unique_ptr deletes the Section, whose vector of
    // unique_ptrs deletes each paragraph in turn. Later sections shift
    // down one position, so their numbers change, but not their addresses.
    sections_.erase(slot);   // destroys the section and every paragraph in it
}
// [/snippet:remove]

void Document::link(ParagraphId from, ParagraphId to) {
    Paragraph& source = existing(from);
    existing(to);   // the target must exist now; it may be deleted later
    if (from == to) throw std::invalid_argument("a paragraph cannot link to itself");
    source.link_ = to;
}

void Document::comment(ParagraphId on, std::string text) {
    existing(on);
    comments_.push_back(Comment{on, std::move(text)});
}

// [snippet:number]
// The paragraph's current number, such as "2.1", worked out from where it
// is in the tree right now. std::nullopt if the paragraph was deleted.
// Nothing is stored, so the number can never be out of date.
std::optional<std::string> Document::number(ParagraphId id) const {
    // id -> paragraph, through the index.
    const Paragraph* paragraph = find(id);
    if (paragraph == nullptr) return std::nullopt;  // deleted: no number
    // paragraph -> its section, through the back-pointer.
    const Section& section = paragraph->section();

    // Where is that section among the sections, and where is the paragraph
    // in its section? Each find_if compares addresses, as in
    // move_paragraph. Both always succeed for a live paragraph.
    const auto in_document = std::find_if(sections_.begin(), sections_.end(),
                                          [&](const auto& s) { return s.get() == &section; });
    const auto in_section = std::find_if(section.paragraphs_.begin(), section.paragraphs_.end(),
                                         [&](const auto& p) { return p.get() == paragraph; });
    // std::distance from begin() to the iterator is the 0-based position;
    // + 1 turns it into the 1-based number a reader expects.
    return std::to_string(std::distance(sections_.begin(), in_document) + 1) + "." +
           std::to_string(std::distance(section.paragraphs_.begin(), in_section) + 1);
}
// [/snippet:number]

std::string Document::render() const {
    std::string out;
    for (std::size_t s = 0; s < sections_.size(); ++s) {
        const Section& section = *sections_[s];
        out += std::to_string(s + 1) + " " + section.title() + "\n";
        for (std::size_t p = 0; p < section.paragraphs_.size(); ++p) {
            const Paragraph& paragraph = *section.paragraphs_[p];
            out += "  " + std::to_string(s + 1) + "." + std::to_string(p + 1) + " " + paragraph.text();
            if (const auto target = paragraph.link()) {
                out += " (see " + number(*target).value_or("a deleted paragraph") + ")";
            }
            out += "\n";
        }
    }
    for (const Comment& comment : comments_) {
        out += "comment on " + number(comment.on).value_or("a deleted paragraph") + ": " +
               comment.text + "\n";
    }
    return out;
}

}  // namespace doc
