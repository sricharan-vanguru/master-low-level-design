#include "document_state.hpp"

#include <stdexcept>

// [snippet:refuse]
// The default for every event: refuse it. The parameters have no names
// because the defaults never use them (that also avoids "unused parameter"
// warnings). There is no return statement: refuse() always throws.
std::unique_ptr<DocumentState> DocumentState::edit(DocumentData&, std::string) {
    refuse("edit");
}
std::unique_ptr<DocumentState> DocumentState::submit(DocumentData&) {
    refuse("submit");
}
std::unique_ptr<DocumentState> DocumentState::approve(DocumentData&, const std::string&) {
    refuse("approve");
}
std::unique_ptr<DocumentState> DocumentState::reject(DocumentData&, const std::string&,
                                                     std::string) {
    refuse("reject");
}
std::unique_ptr<DocumentState> DocumentState::revise(DocumentData&) {
    refuse("revise");
}
std::unique_ptr<DocumentState> DocumentState::archive(DocumentData&) {
    refuse("archive");
}

// name() is virtual, so it gives the real state's name, for example
// "cannot edit while in review". std::string{...} turns each string_view
// into a std::string so they can be joined with +.
void DocumentState::refuse(std::string_view event) const {
    throw std::logic_error{"cannot " + std::string{event} + " while " + std::string{name()}};
}
// [/snippet:refuse]
