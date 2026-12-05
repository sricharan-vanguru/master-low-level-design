#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "document.hpp"

namespace before {

// [snippet:before]
// Every extension is a class derived from one base, overriding the hooks
// it needs; the others stay empty.
// The editor calls before_save on each plugin to change the document,
// then after_save once the text is ready. A plugin that only wants one
// hook still inherits the other, as a function that does nothing.
class EditorPlugin {
public:
    virtual ~EditorPlugin() = default;
    // Virtual with an empty body `{}`, not pure virtual: a derived class may
    // override it, but does not have to.
    virtual void before_save(Document&) {}
    virtual void after_save(const Document&, const std::string& /*text*/) {}

    // `= delete` forbids copying. A plugin is used through a base-class
    // pointer, and copying through the base would copy only the base part
    // (slicing), so copies are ruled out.
    EditorPlugin(const EditorPlugin&) = delete;
    EditorPlugin& operator=(const EditorPlugin&) = delete;

protected:
    // Protected: only a derived class can construct an EditorPlugin, so no
    // one makes a bare plugin that does nothing at all.
    EditorPlugin() = default;
};

// A Template Method: before_save walks the lines, and each derived class
// says what to do with one line.
// The fixed part is the loop "for each line, call edit_line(line)"; the
// varying part is edit_line. So every line edit has to be a class.
class LinePlugin : public EditorPlugin {
public:
    // `final` on a function: no class below LinePlugin may override it, so
    // the loop cannot be replaced, only the step inside it.
    void before_save(Document& document) final;

private:
    // Pure virtual, so each derived class must supply it. Private, so code
    // outside cannot call it: the loop in before_save is what calls it.
    virtual void edit_line(std::string& line) = 0;
};

// Removes the spaces and tabs at the end of each line.
class TrimPlugin : public LinePlugin {  // not final: TrimAndCountPlugin reuses it
private:
    void edit_line(std::string& line) override;
};

// Replaces tabs with spaces, up to the next multiple of width.
class ExpandTabsPlugin final : public LinePlugin {
public:
    explicit ExpandTabsPlugin(int width);  // throws std::invalid_argument below 1

private:
    void edit_line(std::string& line) override;
    int width_;
};

// Works on the whole list of lines, not one line at a time, so it cannot
// use LinePlugin's loop and overrides before_save itself.
class CollapseBlankLinesPlugin final : public EditorPlugin {
public:
    void before_save(Document& document) override;
};

// Derives from TrimPlugin only to reuse its trimming. Counting without
// trimming needs another class, and so does every other combination.
// Its before_save trims (inherited from LinePlugin and TrimPlugin); its
// after_save stores the word count of the saved document.
class TrimAndCountPlugin final : public TrimPlugin {
public:
    void after_save(const Document& document, const std::string& text) override;
    std::size_t words() const { return words_; }  // 0 until the first save

private:
    std::size_t words_ = 0;
};

// Derives from a container to reuse it. add keeps at most limit versions,
// but the inherited push_back, insert, and resize do not.
// Public inheritance makes every std::vector function part of this class,
// so any caller can break the limit. add only drops the oldest when the
// size is exactly equal to the limit, so once the size has gone past it,
// add never drops anything again (the test below shows this).
class SavedVersions : public std::vector<std::string> {
public:
    explicit SavedVersions(std::size_t limit);  // throws std::invalid_argument for 0
    // If full, erases the first (oldest) text, which shifts every other
    // element down by one, then appends the new one.
    void add(std::string text);

private:
    std::size_t limit_;
};

// The editor owns its plugins (std::unique_ptr) and runs them in the
// order they were added: every before_save, then join the lines into the
// text, then every after_save. save returns that text.
class Editor final {
public:
    // Takes ownership: the caller hands over the unique_ptr with std::move
    // or std::make_unique, and the editor deletes the plugin when it dies.
    void add(std::unique_ptr<EditorPlugin> plugin);  // throws std::invalid_argument if null
    // `document` is taken by value, so the caller's document is never changed.
    std::string save(Document document) const;       // the plugins change this copy

private:
    std::vector<std::unique_ptr<EditorPlugin>> plugins_;
};
// [/snippet:before]

}  // namespace before
