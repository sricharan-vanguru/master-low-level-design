#include "reading_list.hpp"

#include <algorithm>

namespace lld::orientation {

// Check first, change second: if the title breaks the rule, return
// before touching titles_, so a refused add leaves the list as it was.
bool ReadingList::add(const std::string& title) {
    if (title.empty() || contains(title)) {
        return false;
    }
    titles_.push_back(title);
    return true;
}

// std::find walks from begin() to end() looking for the title. It returns
// the position where it found it, or end() if it did not, so "not equal
// to end()" means "found".
bool ReadingList::contains(const std::string& title) const {
    return std::find(titles_.begin(), titles_.end(), title) != titles_.end();
}

}  // namespace lld::orientation
