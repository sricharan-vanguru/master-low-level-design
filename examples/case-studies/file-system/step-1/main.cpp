// CS-17 step 1: a short scripted shell session on the in-memory file
// system. Each line shows the command as a shell would take it, then what
// the FileSystem answered.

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
        std::cout << "  " << entry.name << (entry.kind == Kind::directory ? "/" : "") << '\n';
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

void show_trace(const FileSystem& fs, std::string_view path) {
    std::cout << "$ trace " << path << '\n';
    for (const Step& step : fs.trace(path)) {
        std::cout << "  " << step.part << "  ->  " << step.outcome << '\n';
    }
}

}  // namespace

int main() {
    FileSystem fs;
    show("mkdir /docs", fs.mkdir("/docs"));
    show("mkdir -p /docs/notes/2026", fs.mkdir("/docs/notes/2026", Parents::create));
    show("mkdir /work/src", fs.mkdir("/work/src"));
    show("echo plan > /docs/plan.txt", fs.write("/docs/plan.txt", "plan"));
    show("echo ', v2' >> /docs/plan.txt", fs.write("/docs/plan.txt", ", v2", WriteMode::append));
    show_cat(fs, "/docs/plan.txt");
    show_ls(fs, "/docs");
    show_trace(fs, "/docs//notes/./2026/../../plan.txt");
    show_trace(fs, "/docs/../..");
    show("mv /docs/notes /archive", fs.mv("/docs/notes", "/archive"));
    show("mv /archive /archive/2026/old", fs.mv("/archive", "/archive/2026/old"));
    show("mv /docs/plan.txt /archive", fs.mv("/docs/plan.txt", "/archive"));
    show_ls(fs, "/");
    show("rm /archive", fs.rm("/archive"));
    show("rm -r /archive", fs.rm("/archive", Recursive::yes));
    show_cat(fs, "/docs");
    show_ls(fs, "/");
    return 0;
}
