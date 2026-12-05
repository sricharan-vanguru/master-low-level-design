#pragma once

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <variant>

namespace memfs {

// [snippet:node]
// One node type for both files and directories. A Node holds a
// std::variant: either File content or Directory children.
//
// Why a variant here, and not Composite (a Node base class with File and
// Directory classes derived from it)?
//   - The kinds of node are fixed: a file or a directory. The operations
//     keep growing (mkdir, ls, write, read, mv, rm, and in step 2 sizes and
//     search). With a variant, a new operation is one more function that
//     looks at the alternatives; with Composite it is often one more
//     virtual function in every class, or a dynamic_cast.
//   - Most operations treat files and directories differently (read wants
//     a file, ls and mkdir want a directory), so there is little shared
//     behaviour for a base class to hold.
//   - Moving a node between directories never changes its kind, so the
//     variant never needs to switch alternative.
// When Composite fits better: when new kinds keep arriving (links, devices,
// mount points) and each kind answers the same few questions (its size,
// how to print it) in its own way. Then a virtual function per question
// keeps each kind's code together, and adding a kind does not touch the
// existing ones.

struct Node;

// The children of a directory, by name. std::map keeps the names sorted,
// so ls is in a fixed order for free. std::less<> lets find() take a
// std::string_view without first building a std::string.
// Each child is owned by a std::unique_ptr: the directory owns its
// children, so destroying a directory destroys everything below it, and
// nothing else may delete a node. Every node but the root is on the heap,
// so its address never changes while it exists, even when mv hands it to
// another directory; the parent pointers in its children stay valid.
using Children = std::map<std::string, std::unique_ptr<Node>, std::less<>>;

struct File {
    std::string data;  // the bytes of the file; text in the examples
};

struct Directory {
    Children children;
};

struct Node {
    // The directory that owns this node. Non-owning: it only points back
    // up. nullptr only for the root, which has no parent, so ".." at the
    // root is refused. mv must set it when the node changes directory.
    Node* parent = nullptr;
    std::variant<File, Directory> content;
};
// A node does not store its own name: the key in its parent's map is the
// only copy, so a rename cannot leave two names that disagree.
//
// Limit: destroying a node destroys its children first, through the
// unique_ptr destructors, so tearing down a tree recurses once per level.
// The trees in these examples are a few levels deep; a tree thousands of
// levels deep could overflow the stack, and a real system would limit the
// depth or take the tree apart with a loop.
// [/snippet:node]

}  // namespace memfs
