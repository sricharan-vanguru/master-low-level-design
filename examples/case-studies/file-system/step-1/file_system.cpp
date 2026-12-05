#include "file_system.hpp"

#include <memory>
#include <utility>
#include <variant>

namespace memfs {

namespace {

// A node's name: the key under which its parent holds it ("" for the
// root). A node does not store its name, so this looks through the
// parent's children for the one entry that points at this node.
std::string_view name_of(const Node& node) {
    if (node.parent == nullptr) return {};
    // Structured binding: each map element is a (name, child) pair.
    for (const auto& [name, child] : std::get<Directory>(node.parent->content).children) {
        if (child.get() == &node) return name;
    }
    return {};  // not reached while the parent pointers are correct
}

// A node's absolute path, built by following parent pointers up to the
// root. Used for messages and traces, so its cost (depth x siblings) only
// matters when something is reported.
std::string path_of(const Node& node) {
    std::vector<std::string_view> names;  // from this node up to just below the root
    for (const Node* at = &node; at->parent != nullptr; at = at->parent) {
        names.push_back(name_of(*at));
    }
    if (names.empty()) return "/";
    std::string path;
    // The names were collected bottom-up, so read them in reverse.
    for (auto name = names.rbegin(); name != names.rend(); ++name) {
        path += '/';
        path += *name;
    }
    return path;
}

Kind kind_of(const Node& node) noexcept {
    return std::holds_alternative<Directory>(node.content) ? Kind::directory : Kind::file;
}

std::string quoted(std::string_view name) { return "'" + std::string{name} + "'"; }

}  // namespace

// The walk is shared by const operations (ls, read) and changing ones
// (mkdir, mv), so it hands out pointers to const. Every node belongs to
// this FileSystem, none was created const, and this member function is not
// const, so a changing operation may remove the const: that is what
// const_cast does here.
Node& FileSystem::mutable_node(const Node& node) { return const_cast<Node&>(node); }

// [snippet:walk]
// Follows `parts` from the root, one at a time, and returns the node
// reached. The rules, in order, for each part:
//   1. The node reached so far must be a directory, even for "." and "..":
//      "/a.txt/.." is refused (not_a_directory), as a shell would.
//   2. "." stays where it is.
//   3. ".." goes to the parent. At the root it is refused (invalid_path):
//      the root has no parent, and "/.." is not quietly the root.
//   4. Any other part must be a child's name (not_found otherwise), unless
//      `missing` is OnMissing::stop: then the walk stops there without
//      refusing, and Reached::used says how many parts it followed.
// If `trace` is not null, each part read is added to it with the path
// reached, or with the reason the walk stopped.
Result<FileSystem::Reached> FileSystem::walk(const std::vector<std::string>& parts,
                                             OnMissing missing, std::vector<Step>* trace) const {
    // Records the refusal in the trace (if any) and returns it. A lambda
    // that captures `trace`, a pointer, by reference; it adds to the
    // caller's list through that pointer (a copy of the pointer would work too).
    auto refuse = [&trace](const std::string& part, Failure failure) -> Result<Reached> {
        if (trace != nullptr) trace->push_back(Step{part, "error: " + failure.reason});
        return failure;
    };
    const Node* at = &root_;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        const std::string& part = parts[i];
        const auto* dir = std::get_if<Directory>(&at->content);
        if (dir == nullptr) {
            return refuse(part, Failure{Error::not_a_directory,
                                        path_of(*at) + " is a file, so it has no " + quoted(part)});
        }
        if (part == ".") {
            // stay at `at`
        } else if (part == "..") {
            if (at->parent == nullptr) {
                return refuse(part,
                              Failure{Error::invalid_path,
                                      "'..' at / would go above the root, which has no parent"});
            }
            at = at->parent;
        } else {
            auto child = dir->children.find(part);
            if (child == dir->children.end()) {
                if (missing == OnMissing::stop) return Reached{at, i};
                return refuse(part, Failure{Error::not_found, quoted(part) + " does not exist in " +
                                                                  path_of(*at)});
            }
            at = child->second.get();
        }
        if (trace != nullptr) trace->push_back(Step{part, path_of(*at)});
    }
    return Reached{at, parts.size()};
}
// [/snippet:walk]

Result<const Node*> FileSystem::locate(std::string_view path) const {
    auto parts = split_path(path);
    if (!parts.ok()) return parts.failure();
    auto reached = walk(parts.value(), OnMissing::refuse);
    if (!reached.ok()) return reached.failure();
    return reached.value().node;
}

// [snippet:target]
// For a change: the directory that holds (or will hold) the last part of
// the path, and that last part as a name. The last part must be a real
// name, so "/docs/.." or "/docs/." cannot be created, removed, or moved.
// The name is returned as a std::string built here, before any change, so
// a later step can move it into the tree instead of copying it (in mv, the
// commit then allocates nothing at all).
Result<FileSystem::Target> FileSystem::target(std::vector<std::string> parts) {
    if (parts.empty()) return Failure{Error::is_root, "this change cannot apply to /"};
    std::string name = std::move(parts.back());
    parts.pop_back();
    if (!is_valid_name(name)) {
        return Failure{Error::invalid_path,
                       quoted(name) + " cannot name an entry; the last part must be a real name"};
    }
    auto reached = walk(parts, OnMissing::refuse);
    if (!reached.ok()) return reached.failure();
    const Node* parent = reached.value().node;
    if (!std::holds_alternative<Directory>(parent->content)) {
        return Failure{Error::not_a_directory,
                       path_of(*parent) + " is a file, so it cannot hold " + quoted(name)};
    }
    return Target{&mutable_node(*parent), std::move(name)};
}
// [/snippet:target]

// [snippet:mkdir]
Status FileSystem::mkdir(std::string_view path, Parents parents) {
    auto parts = split_path(path);
    if (!parts.ok()) return parts.failure();
    if (parts.value().empty()) {
        // The root always exists; mkdir -p accepts a directory that exists.
        if (parents == Parents::create) return Done{};
        return Failure{Error::already_exists, "/ always exists"};
    }

    if (parents == Parents::must_exist) {
        auto place = target(std::move(parts.value()));
        if (!place.ok()) return place.failure();
        auto& [parent, name] = place.value();
        Children& children = std::get<Directory>(parent->content).children;
        if (children.contains(name)) {
            return Failure{Error::already_exists, join(path_of(*parent), name) + " already exists"};
        }
        // Allocate the node first. emplace then either inserts it or, if it
        // throws (out of memory), leaves the map unchanged and the node is
        // freed with `node`.
        auto node = std::make_unique<Node>(Node{parent, Directory{}});
        children.emplace(std::move(name), std::move(node));
        return Done{};
    }

    // With parents: follow the directories that exist, and stop at the first
    // missing name. Everything from there on is to be created.
    const std::vector<std::string>& all = parts.value();
    auto reached = walk(all, OnMissing::stop);
    if (!reached.ok()) return reached.failure();
    const auto [found, used] = reached.value();
    if (used == all.size()) {
        if (std::holds_alternative<Directory>(found->content)) return Done{};
        return Failure{Error::already_exists, path_of(*found) + " exists and is a file"};
    }
    // A directory that does not exist yet has no "." or "..", so the parts
    // still to be created must all be plain names. This is checked before
    // anything is built.
    for (std::size_t i = used; i < all.size(); ++i) {
        if (!is_valid_name(all[i])) {
            return Failure{Error::invalid_path,
                           quoted(all[i]) + " follows a directory that does not exist yet"};
        }
    }
    // Build first: the missing directories as a chain hanging from `top`,
    // not yet in the tree. If memory runs out here, `top` frees the chain.
    Node& parent = mutable_node(*found);
    auto top = std::make_unique<Node>(Node{&parent, Directory{}});
    Node* bottom = top.get();
    for (std::size_t i = used + 1; i < all.size(); ++i) {
        auto child = std::make_unique<Node>(Node{bottom, Directory{}});
        Node* next = child.get();  // read before std::move empties `child`
        std::get<Directory>(bottom->content).children.emplace(all[i], std::move(child));
        bottom = next;
    }
    // Then commit: one insertion links the whole chain into the tree, or,
    // if it throws, changes nothing.
    std::get<Directory>(parent.content).children.emplace(all[used], std::move(top));
    return Done{};
}
// [/snippet:mkdir]

Result<std::vector<Entry>> FileSystem::ls(std::string_view path) const {
    auto found = locate(path);
    if (!found.ok()) return found.failure();
    const Node& node = *found.value();
    std::vector<Entry> entries;
    if (const auto* dir = std::get_if<Directory>(&node.content)) {
        // The map is sorted by name, so the entries come out sorted.
        for (const auto& [name, child] : dir->children) {
            entries.push_back(Entry{name, kind_of(*child)});
        }
    } else {
        entries.push_back(Entry{std::string{name_of(node)}, Kind::file});
    }
    return entries;
}

// [snippet:write]
Status FileSystem::write(std::string_view path, std::string_view data, WriteMode mode) {
    auto parts = split_path(path);
    if (!parts.ok()) return parts.failure();
    if (parts.value().empty()) return Failure{Error::is_a_directory, "/ is a directory"};
    auto place = target(std::move(parts.value()));
    if (!place.ok()) return place.failure();
    auto& [parent, name] = place.value();
    Children& children = std::get<Directory>(parent->content).children;

    auto existing = children.find(name);
    if (existing == children.end()) {
        // A new file: build the node, bytes and all, then insert it in one
        // step. Append to a missing file creates it, as >> does.
        auto node = std::make_unique<Node>(Node{parent, File{std::string{data}}});
        children.emplace(std::move(name), std::move(node));
        return Done{};
    }
    auto* file = std::get_if<File>(&existing->second->content);
    if (file == nullptr) {
        return Failure{Error::is_a_directory, join(path_of(*parent), name) + " is a directory"};
    }
    // std::string promises that if assign or append throws (for example,
    // out of memory), the string is left as it was. So these lines either
    // change the file completely or not at all.
    if (mode == WriteMode::overwrite) {
        file->data.assign(data);
    } else {
        file->data.append(data);
    }
    return Done{};
}
// [/snippet:write]

Result<std::string> FileSystem::read(std::string_view path) const {
    auto found = locate(path);
    if (!found.ok()) return found.failure();
    const auto* file = std::get_if<File>(&found.value()->content);
    if (file == nullptr) {
        return Failure{Error::is_a_directory, path_of(*found.value()) + " is a directory"};
    }
    return file->data;
}

// [snippet:mv]
// mv checks everything first: both paths, that the source exists, that the
// destination's directory exists and the name there is free, and that a
// directory is not moving into itself. Only then does it relink the node.
Status FileSystem::mv(std::string_view from, std::string_view to) {
    auto from_parts = split_path(from);
    if (!from_parts.ok()) return from_parts.failure();
    auto to_parts = split_path(to);
    if (!to_parts.ok()) return to_parts.failure();
    if (from_parts.value().empty()) return Failure{Error::is_root, "/ cannot be moved"};
    if (to_parts.value().empty()) {
        return Failure{Error::already_exists, "/ already exists, and mv never replaces anything"};
    }

    auto source = target(std::move(from_parts.value()));
    if (!source.ok()) return source.failure();
    Node* from_parent = source.value().parent;
    Children& from_children = std::get<Directory>(from_parent->content).children;
    auto entry = from_children.find(source.value().name);
    if (entry == from_children.end()) {
        return Failure{Error::not_found, quoted(source.value().name) + " does not exist in " +
                                             path_of(*from_parent)};
    }
    Node* node = entry->second.get();

    auto destination = target(std::move(to_parts.value()));
    if (!destination.ok()) return destination.failure();
    auto& [to_parent, to_name] = destination.value();
    Children& to_children = std::get<Directory>(to_parent->content).children;
    // This also refuses `mv /a /a`: the destination exists (it is the source).
    if (to_children.contains(to_name)) {
        return Failure{Error::already_exists,
                       join(path_of(*to_parent), to_name) +
                           " already exists, and mv never replaces anything"};
    }
    // A directory cannot go inside itself. Climb from the new parent to the
    // root: meeting the node on the way means the new parent is the node or
    // lies below it. (For a file, the climb never meets it: a file is never
    // anyone's parent.)
    for (const Node* up = to_parent; up != nullptr; up = up->parent) {
        if (up == node) {
            return Failure{Error::into_itself, path_of(*node) + " cannot move into " +
                                                   join(path_of(*to_parent), to_name) +
                                                   ", which is itself or below it"};
        }
    }

    // Commit. Nothing below allocates, so nothing below can fail.
    // extract unlinks the map entry and hands it over as a "node handle";
    // the Node itself stays where it is in memory.
    auto handle = from_children.extract(entry);
    handle.key() = std::move(to_name);  // the new name, built by target() above
    node->parent = to_parent;           // keep the back pointer correct
    // Inserting a node handle reuses its memory, so it does not allocate.
    to_children.insert(std::move(handle));
    return Done{};
}
// [/snippet:mv]

// [snippet:rm]
Status FileSystem::rm(std::string_view path, Recursive recursive) {
    auto parts = split_path(path);
    if (!parts.ok()) return parts.failure();
    if (parts.value().empty()) return Failure{Error::is_root, "/ cannot be removed"};
    auto place = target(std::move(parts.value()));
    if (!place.ok()) return place.failure();
    auto& [parent, name] = place.value();
    Children& children = std::get<Directory>(parent->content).children;
    auto entry = children.find(name);
    if (entry == children.end()) {
        return Failure{Error::not_found, quoted(name) + " does not exist in " + path_of(*parent)};
    }
    const auto* dir = std::get_if<Directory>(&entry->second->content);
    if (dir != nullptr && !dir->children.empty() && recursive == Recursive::no) {
        return Failure{Error::not_empty, join(path_of(*parent), name) +
                                             " is not empty; remove it recursively"};
    }
    // Erasing the entry destroys its unique_ptr, which destroys the node
    // and, through their own unique_ptrs, everything below it.
    children.erase(entry);
    return Done{};
}
// [/snippet:rm]

// [snippet:trace]
std::vector<Step> FileSystem::trace(std::string_view path) const {
    std::vector<Step> steps;
    auto parts = split_path(path);
    if (!parts.ok()) {
        steps.push_back(Step{std::string{path}, "error: " + parts.failure().reason});
        return steps;
    }
    steps.push_back(Step{"/", "/"});  // every walk starts at the root
    // The walk records its own refusal in `steps`, so its Result is not
    // needed; static_cast<void> says that ignoring it is deliberate.
    static_cast<void>(walk(parts.value(), OnMissing::refuse, &steps));
    return steps;
}
// [/snippet:trace]

bool FileSystem::consistent() const {
    if (root_.parent != nullptr) return false;
    // Visit every node with a list of nodes still to check, instead of
    // recursion, so a deep tree cannot overflow the call stack.
    std::vector<const Node*> pending{&root_};
    while (!pending.empty()) {
        const Node* at = pending.back();
        pending.pop_back();
        const auto* dir = std::get_if<Directory>(&at->content);
        if (dir == nullptr) continue;
        for (const auto& [name, child] : dir->children) {
            if (child == nullptr || child->parent != at || !is_valid_name(name)) return false;
            pending.push_back(child.get());
        }
    }
    return true;
}

}  // namespace memfs
