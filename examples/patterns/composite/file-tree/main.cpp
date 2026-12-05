#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

#include "before.hpp"
#include "tree.hpp"

int main() {
    {
        // [snippet:before-usage]
        // The braces fill the struct's members in order: name "home", an
        // empty files list, and an empty folders list.
        before::Folder home{"home", {}, {}};
        // A folder "docs" holding one file, report.txt of 2048 bytes. The
        // inner {{"report.txt", 2048}} is a list of one File. push_back
        // stores the new folder, by value, at the end of home.folders.
        home.folders.push_back({"docs", {{"report.txt", 2048}}, {}});  // added first
        home.files.push_back({"notes.txt", 120});  // added second, but listed first
        std::cout << "before:\n" << before::listing(home);
        std::cout << "before, files: " << before::file_count(home) << "\n";
        // [/snippet:before-usage]
    }

    // [snippet:usage]
    // main owns the root folder through a std::unique_ptr; the root owns
    // everything else. `home->` calls a member through the pointer.
    auto home = std::make_unique<Folder>("home");
    // add_folder and add_file create the child inside its folder and hand
    // back a reference to it. The folder owns the child; `docs`, `drafts`,
    // and `idea` are only names for nodes that live inside the tree.
    Folder& docs = home->add_folder("docs");
    docs.add_file("report.txt", 2048);
    Folder& drafts = docs.add_folder("drafts");
    const File& idea = drafts.add_file("idea.txt", 30);
    home->add_file("notes.txt", 120);
    // Calls can be chained: add_folder returns the new folder, and
    // add_file is then called on it.
    home->add_folder("photos").add_file("cat.jpg", 500000);

    // list appends to a string the caller provides, starting at depth 0.
    std::string out;
    home->list(out, 0);
    std::cout << "tree:\n" << out;
    std::cout << "files: " << home->file_count() << "\n";
    std::cout << "path: " << idea.path() << "\n";

    // Move drafts up to home: the folder and everything in it.
    // docs.remove hands back the std::unique_ptr that owned drafts, and
    // home->add takes it over. Only the pointer moves: the drafts folder
    // and idea.txt stay where they are in memory, so `idea` and `drafts`
    // still refer to them, and idea.path() now reports the new path.
    home->add(docs.remove("drafts"));
    std::cout << "moved: " << idea.path() << "\n";

    // Try to put docs inside a folder of its own.
    // `taken` now owns docs. The reference `docs` is still good, because
    // the folder was not destroyed, only handed to a new owner.
    std::unique_ptr<Node> taken = home->remove("docs");
    Folder& archive = docs.add_folder("archive");
    try {
        // std::move(taken) moves nothing by itself; it only lets `taken`
        // bind to add's `&&` parameter. add finds that docs contains
        // archive, throws std::invalid_argument, and never moves from it.
        archive.add(std::move(taken));
    } catch (const std::invalid_argument& error) {
        // error.what() is the message the throw was given.
        std::cout << "refused: " << error.what() << "\n";
    }
    // Using `taken` after std::move(taken) is normally a mistake. It is
    // safe here only because add promises to move from it on success
    // alone, and that add threw.
    home->add(std::move(taken));  // the failed add left it with us

    out.clear();  // empty the string, so the second listing starts fresh
    home->list(out, 0);
    std::cout << "tree:\n" << out;
    // [/snippet:usage]
}
