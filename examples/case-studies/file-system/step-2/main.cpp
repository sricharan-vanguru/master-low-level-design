// CS-17 step 2: a short scripted shell session on the in-memory file
// system, now with sizes, a quota, and search by name. Each line shows the
// command as a shell would take it, then what the FileSystem answered.

#include <iostream>
#include <string>
#include <string_view>

#include "file_system.hpp"

using namespace memfs;

namespace {

// Prints "ok", or the code and reason of a refusal.
void show(std::string_view command, const Status& status) {
    std::cout << "$ " << command << '\n';
    if (status.ok()) {
        std::cout << "  ok\n";
    } else {
        std::cout << "  refused (" << to_string(status.error()) << "): " << status.reason() << '\n';
    }
}

void show_ls(const FileSystem& fs, std::string_view path) {
    std::cout << "$ ls " << path << '\n';
    auto listed = fs.ls(path);
    if (!listed.ok()) {
        std::cout << "  refused (" << to_string(listed.error()) << "): " << listed.reason() << '\n';
        return;
    }
    for (const Entry& entry : listed.value()) {
        std::cout << "  " << entry.name << (entry.kind == Kind::directory ? "/" : "") << "  "
                  << entry.size << " bytes\n";
    }
}

void show_cat(const FileSystem& fs, std::string_view path) {
    std::cout << "$ cat " << path << '\n';
    auto text = fs.read(path);
    if (text.ok()) {
        std::cout << "  " << text.value() << '\n';
    } else {
        std::cout << "  refused (" << to_string(text.error()) << "): " << text.reason() << '\n';
    }
}

void show_find(const FileSystem& fs, std::string_view start, std::string_view pattern) {
    std::cout << "$ find " << start << " -name '" << pattern << "'\n";
    auto hits = fs.search(start, pattern);
    if (!hits.ok()) {
        std::cout << "  refused (" << to_string(hits.error()) << "): " << hits.reason() << '\n';
        return;
    }
    for (const std::string& path : hits.value()) std::cout << "  " << path << '\n';
}

}  // namespace

int main() {
    FileSystem fs;
    show("mkdir -p /docs/notes", fs.mkdir("/docs/notes", Parents::create));
    show("mkdir /work", fs.mkdir("/work"));
    show("echo plan > /docs/plan.txt", fs.write("/docs/plan.txt", "plan"));
    show("echo 'call Sam' > /docs/notes/todo.txt", fs.write("/docs/notes/todo.txt", "call Sam"));
    show("echo draft > /work/plan.txt", fs.write("/work/plan.txt", "draft"));
    show_ls(fs, "/");
    show_ls(fs, "/docs");
    show("quota /docs 16", fs.set_quota("/docs", 16));
    show("echo ', v2' >> /docs/plan.txt", fs.write("/docs/plan.txt", ", v2", WriteMode::append));
    show("echo ' and Kim' >> /docs/notes/todo.txt",
         fs.write("/docs/notes/todo.txt", " and Kim", WriteMode::append));
    show("mv /work/plan.txt /docs/notes/plan.txt", fs.mv("/work/plan.txt", "/docs/notes/plan.txt"));
    show("mv /docs/plan.txt /docs/notes/old-plan.txt",
         fs.mv("/docs/plan.txt", "/docs/notes/old-plan.txt"));
    show_ls(fs, "/docs/notes");
    show_find(fs, "/", "*plan*");
    show_find(fs, "/docs", "?odo.txt");
    show_find(fs, "/", "a/b");
    show("rm -r /docs/notes", fs.rm("/docs/notes", Recursive::yes));
    show("echo 'call Sam and Kim' > /docs/todo.txt",
         fs.write("/docs/todo.txt", "call Sam and Kim"));
    show_cat(fs, "/docs/todo.txt");
    show_ls(fs, "/");
    return 0;
}
