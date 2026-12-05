// CPP-10 flawed example: deleting a derived object through a pointer to a
// base class whose destructor is not virtual. Only the base part is
// destroyed: the derived class's std::string is never destroyed, and the
// deletion itself has undefined behaviour. Compiled to show it compiles
// without a warning (the base has no virtual functions, so compilers do not
// check); never run.
//
// Ownership: intended to be owned by std::unique_ptr<Record>.
// Thread safety: none.
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

// [snippet:no-virtual]
// Written as a plain record, not designed as a base class.
struct Record {
    int id = 0;
    // Spelled out here only to make the point visible: this destructor is
    // NOT virtual, so a delete through a Record* does not look for a derived
    // class's destructor. If the object is really a LoanRecord, that delete
    // is undefined behaviour; in practice only ~Record runs.
    ~Record() = default;  // not virtual
};

// Someone derives from it to "reuse" the id member. (A struct inherits
// publicly by default.) LoanRecord adds a std::string, which owns heap
// memory that only ~LoanRecord would free.
struct LoanRecord : Record {
    std::string title;
};

void store() {
    // A vector of owning pointers to the BASE type. Each element will one
    // day call `delete` on a Record*.
    std::vector<std::unique_ptr<Record>> records;
    // A LoanRecord on the heap, owned by a std::unique_ptr<LoanRecord>.
    auto loan = std::make_unique<LoanRecord>();
    // Long enough that the string stores its characters on the heap rather
    // than inside the string object itself.
    loan->title = "A title long enough to be allocated on the heap";
    // Compiles without complaint: unique_ptr<LoanRecord> converts to
    // unique_ptr<Record>. The new owner remembers only "this is a Record",
    // so the information "really a LoanRecord" is lost right here.
    records.push_back(std::move(loan));
    // At the closing brace, records is destroyed, and with it the pointer.
}  // ~unique_ptr<Record> calls delete on a Record*: undefined behaviour,
   // and in practice ~LoanRecord never runs, so `title` leaks
// [/snippet:no-virtual]

}  // namespace

int main() { store(); }
