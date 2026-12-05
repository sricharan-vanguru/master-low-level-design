#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class Folder;

// [snippet:node]
// The component: what files and folders have in common. Nodes are held
// through std::unique_ptr and never copied or moved, because each
// folder's children point back at it.
// Every node has a name and a parent, so Node stores them and writes
// name(), parent(), and path() once for both kinds. The two jobs whose
// answer depends on the kind (file_count and list) are pure virtual:
// `= 0` means Node has no body for them, so Node is abstract (no plain
// Node can be made) and File and Folder must each supply their own.
class Node {
public:
    // A virtual destructor, so that destroying a File or Folder through a
    // std::unique_ptr<Node> runs the right destructor for its real kind.
    virtual ~Node() = default;
    // `= delete` forbids copying. Declaring the copy operations also stops
    // the compiler from writing move operations, so a Node cannot be moved
    // either: a node stays at one address for its whole life.
    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;

    const std::string& name() const { return name_; }
    const Folder* parent() const { return parent_; }  // null for a root or a removed node
    std::string path() const;                          // "home/docs/report.txt"

    // How many files this node holds: 1 for a file, the total below it for
    // a folder. Each kind gives its own answer.
    virtual std::size_t file_count() const = 0;
    // Appends this node's lines to `out`, indented by `depth` levels. A
    // folder appends its own line and then its children's.
    virtual void list(std::string& out, int depth) const = 0;  // one line per node

protected:
    // protected: only File and Folder can call it, so a Node is always
    // made as one of them. explicit stops a plain string from turning into
    // a Node by accident.
    explicit Node(std::string name);  // throws for an empty name or one containing '/'

private:
    // `friend` gives Folder access to these private members. It is how
    // Folder::add and Folder::remove set and clear a child's parent_,
    // while no other code, not even a future derived class, can.
    friend class Folder;  // only a folder sets or clears its children's parent
    std::string name_;
    // A raw pointer that observes and never owns: the folder owns this
    // node, not the other way round. `= nullptr` means "no parent yet".
    Folder* parent_ = nullptr;  // observer: the folder that owns this node
};
// [/snippet:node]

// [snippet:file]
// A leaf: it has no children.
// `final` means no class can derive from File. `public Node` makes every
// File usable wherever a Node is expected.
class File final : public Node {
public:
    // The part after `:` runs before the body: it hands the name to the
    // Node constructor (std::move passes the string on without copying
    // it) and stores the size. Node's constructor throws
    // std::invalid_argument for a bad name, so a File with one is never made.
    File(std::string name, std::uint64_t bytes) : Node{std::move(name)}, bytes_{bytes} {}
    std::uint64_t bytes() const { return bytes_; }

    // `override` asks the compiler to check that this really replaces a
    // virtual function of Node. A file holds exactly one file: itself.
    std::size_t file_count() const override { return 1; }
    // Appends one line: the name and size, indented two spaces per level.
    void list(std::string& out, int depth) const override;

private:
    std::uint64_t bytes_;
};
// [/snippet:file]

// [snippet:folder]
// The composite: a node that owns other nodes, files and folders alike.
// It is itself a Node, so a folder can sit inside another folder, and
// code that works on a Node works on a whole folder just as on one file.
class Folder final : public Node {
public:
    explicit Folder(std::string name) : Node{std::move(name)} {}

    // Make a new file or folder inside this one and return a reference to
    // it, so calls can be chained. The reference stays valid while the
    // node exists, even if it is later moved to another folder. Both throw
    // std::invalid_argument, and then nothing is added: for a bad name the
    // Node constructor refuses it, for a duplicate one add refuses it.
    File& add_file(std::string name, std::uint64_t bytes);
    Folder& add_folder(std::string name);

    // Takes a node made elsewhere, or removed from another folder.
    // Throws std::invalid_argument, and leaves the node with the caller,
    // if it is null, its name is already used here, or it is this folder
    // or a folder that contains this one.
    // The parameter is an rvalue reference (`&&`), not a by-value
    // std::unique_ptr: nothing is moved out of the caller's pointer until
    // add itself does it, after every check has passed. On success the
    // caller's pointer is left empty, and add returns the added node.
    Node& add(std::unique_ptr<Node>&& child);

    // Hands the node back to the caller, with no parent; null if absent.
    // The caller then owns it: dropping the pointer destroys the node and
    // everything in it, and passing it to add puts it somewhere else.
    std::unique_ptr<Node> remove(std::string_view name);

    // Look up a direct child by name (not grandchildren). Two versions:
    // the second is used on a const Folder and gives back a const Node*.
    // std::string_view lets a caller pass a string literal or a
    // std::string without making a copy.
    Node* find(std::string_view name);  // observer; null if absent
    const Node* find(std::string_view name) const;

    std::size_t file_count() const override;
    void list(std::string& out, int depth) const override;

private:
    // One list for both kinds. Each std::unique_ptr<Node> owns one child,
    // which may be a File or a Folder; destroying the folder destroys them
    // all. Because there is one list, the order of adding is kept.
    std::vector<std::unique_ptr<Node>> children_;  // in the order they were added
};
// [/snippet:folder]
