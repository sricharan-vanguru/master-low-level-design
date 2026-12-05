#include "member.hpp"

#include <stdexcept>
#include <utility>

bool MemberDirectory::contains(int id) const {
    return members_.contains(id);
}

void MemberDirectory::add(Member member) {
    const int id = member.id;
    if (!members_.emplace(id, std::move(member)).second) {
        throw std::invalid_argument{"member " + std::to_string(id) + " already exists"};
    }
}

std::size_t MemberDirectory::size() const {
    return members_.size();
}

const std::map<int, Member>& MemberDirectory::members() const {
    return members_;
}
