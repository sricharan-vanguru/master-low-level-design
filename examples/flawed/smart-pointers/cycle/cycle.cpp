// FLAWED (intentional), CPP-07: a shared_ptr cycle. The reading group owns
// its members and each member owns the group, so neither reference count
// can reach zero: both objects leak when the last outside pointer goes.
// No undefined behaviour, but a memory leak (a leak checker would report
// it). Compiled but never run as a test. Corrected version:
// cpp/smart-pointers/cycle.
#include <iostream>
#include <memory>
#include <string>
#include <vector>

// [snippet:cycle]
// FLAWED. A reader and a reading group that point at each other, both
// with shared_ptr, so each one counts as an owner of the other.
// `struct ReadingGroup;` only announces the name, so Reader can mention
// it before the full definition below.
struct ReadingGroup;

struct Reader {
    std::string name;
    // The mistake: a reader does not need to keep its group alive, only to
    // find it. Owning it here is what closes the circle.
    std::shared_ptr<ReadingGroup> group;  // owns the group...
};

struct ReadingGroup {
    std::string book;
    std::vector<std::shared_ptr<Reader>> readers;  // ...which owns the reader
};
// [/snippet:cycle]

int main() {
    // [snippet:leak]
    // FLAWED. Each make_shared creates an object on the heap with a count of
    // 1 (the local variable). ReadingGroup{"Middlemarch", {}} sets book and
    // an empty readers list. Reader{"Ada", group} copies `group`, so the
    // group's count becomes 2: the local `group` and Ada's member.
    auto group = std::make_shared<ReadingGroup>(ReadingGroup{"Middlemarch", {}});
    auto ada = std::make_shared<Reader>(Reader{"Ada", group});
    // push_back copies `ada` into the vector: Ada's count becomes 2 too.
    group->readers.push_back(ada);
    // Both counts are now 2. When the locals go, each drops only to 1: the
    // group's last owner is inside Ada, and Ada's last owner is inside the group.
    // At the end of main, `group` and `ada` are destroyed, but each object is
    // still owned by the other: use_count never reaches zero, and neither
    // destructor runs.
    // [/snippet:leak]
    std::cout << group.use_count() << ' ' << ada.use_count() << '\n';
}
