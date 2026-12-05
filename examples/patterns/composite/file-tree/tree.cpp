#include "tree.hpp"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

Node::Node(std::string name) : name_{std::move(name)} {
    if (name_.empty() || name_.find('/') != std::string::npos) {
        throw std::invalid_argument{"a name must be non-empty and must not contain '/'"};
    }
}

// [snippet:path]
// The node's full path, such as "home/docs/drafts/idea.txt". It starts
// with this node's own name and climbs the parent pointers to the root,
// putting each folder's name and a "/" in front. The walk ends at the
// node whose parent_ is null: the root, or a node that has been removed.
// A node with no parent therefore has its bare name as its path.
std::string Node::path() const {
    std::string out = name_;
    // The loop variable starts at this node's parent and steps one folder
    // up each time round (folder = folder->parent_), until there is none.
    for (const Folder* folder = parent_; folder != nullptr; folder = folder->parent_) {
        out = folder->name() + "/" + out;  // prepend: the parent's name goes first
    }
    return out;
}
// [/snippet:path]

void File::list(std::string& out, int depth) const {
    out += std::string(static_cast<std::size_t>(depth) * 2, ' ') + name() + " (" +
           std::to_string(bytes_) + " bytes)\n";
}

// [snippet:add]
// Puts `child` into this folder, after three checks. Each failed check
// throws std::invalid_argument before anything has changed, so a refused
// child is still owned by the caller's pointer and the tree is untouched.
Node& Folder::add(std::unique_ptr<Node>&& child) {
    // An empty std::unique_ptr converts to false: there is no node to add.
    if (!child) {
        throw std::invalid_argument{"cannot add an empty node"};
    }
    // Names must be unique among a folder's direct children.
    if (find(child->name()) != nullptr) {
        throw std::invalid_argument{name() + " already has " + child->name()};
    }
    // The cycle check. Walk up from this folder to the root: this folder,
    // its parent, its parent's parent, and so on. If one of them is the
    // node being added, then that node is this folder or contains it, and
    // adding it would put a folder inside itself. child.get() is the raw
    // address of the node, without giving up ownership.
    for (const Folder* folder = this; folder != nullptr; folder = folder->parent_) {
        if (folder == child.get()) {
            throw std::invalid_argument{"cannot put " + child->name() + " inside itself or a folder it contains"};
        }
    }
    // Every check has passed: only now take ownership.
    child->parent_ = this;                  // the child now knows its folder
    children_.push_back(std::move(child));  // the folder now owns it; child is left empty
    // children_.back() is the pointer just stored; `*` gives the node it
    // owns. (`child` cannot be used here: it was emptied by the move.)
    return *children_.back();
}

// Takes the child called `name` out of this folder and gives its
// ownership to the caller. Returns an empty pointer if there is no such
// child, and then changes nothing.
std::unique_ptr<Node> Folder::remove(std::string_view name) {
    // std::find_if walks the list and stops at the first element for which
    // the lambda says true. [name] copies the string_view into the lambda:
    // only a pointer and a length, not the characters. The result is an iterator:
    // a position in the vector, or children_.end() if nothing matched.
    const auto it = std::find_if(children_.begin(), children_.end(),
                                 [name](const auto& child) { return child->name() == name; });
    if (it == children_.end()) {
        return nullptr;  // not found: an empty std::unique_ptr
    }
    // *it is the std::unique_ptr in the vector. Moving from it hands the
    // node to `removed` and leaves an empty pointer in the vector...
    std::unique_ptr<Node> removed = std::move(*it);
    // ...which erase then takes out, closing the gap. The later children
    // keep their order. `it` is no longer valid after this line.
    children_.erase(it);
    removed->parent_ = nullptr;  // it is in no folder now
    return removed;
}
// [/snippet:add]

File& Folder::add_file(std::string name, std::uint64_t bytes) {
    auto file = std::make_unique<File>(std::move(name), bytes);
    File& added = *file;
    add(std::move(file));
    return added;
}

Folder& Folder::add_folder(std::string name) {
    auto folder = std::make_unique<Folder>(std::move(name));
    Folder& added = *folder;
    add(std::move(folder));
    return added;
}

Node* Folder::find(std::string_view name) {
    for (const auto& child : children_) {
        if (child->name() == name) {
            return child.get();
        }
    }
    return nullptr;
}

const Node* Folder::find(std::string_view name) const {
    for (const auto& child : children_) {
        if (child->name() == name) {
            return child.get();
        }
    }
    return nullptr;
}

// [snippet:folder-impl]
// A folder's file count is the sum of its children's counts. It does not
// ask what kind each child is: the virtual call goes to File::file_count
// (which answers 1) or to Folder::file_count (which repeats this loop one
// level down). The recursion ends at files, which answer 1, and at
// empty folders, which answer 0.
std::size_t Folder::file_count() const {
    std::size_t count = 0;
    // `const auto& child` is a reference to each std::unique_ptr in the
    // list, so nothing is copied; `child->` reaches the node it owns.
    for (const auto& child : children_) {
        count += child->file_count();  // a file or a whole folder: the same call
    }
    return count;
}

// A folder lists itself as "name/" at its own depth, then asks each child,
// in the order they were added, to list itself one level deeper. A child
// folder does the same, so the indentation grows by two spaces per level.
void Folder::list(std::string& out, int depth) const {
    // std::string(n, ' ') is n spaces; static_cast turns the int depth into
    // the unsigned size type that this constructor takes.
    out += std::string(static_cast<std::size_t>(depth) * 2, ' ') + name() + "/\n";
    for (const auto& child : children_) {
        child->list(out, depth + 1);  // the same call for a file or a folder
    }
}
// [/snippet:folder-impl]
