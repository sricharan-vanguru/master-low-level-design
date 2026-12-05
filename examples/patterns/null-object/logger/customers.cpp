#include "customers.hpp"

#include <stdexcept>
#include <utility>

void CustomerDirectory::add(Customer customer) {
    if (customer.id.empty()) {
        throw std::invalid_argument{"add: a customer needs an id"};
    }
    if (customer.discount_percent < 0 || customer.discount_percent > 100) {
        throw std::invalid_argument{"add: discount must be 0 to 100"};
    }
    std::string id = customer.id;
    if (!by_id_.emplace(std::move(id), std::move(customer)).second) {
        throw std::invalid_argument{"add: repeated customer id"};
    }
}

std::optional<Customer> CustomerDirectory::find(std::string_view id) const {
    const auto found = by_id_.find(id);
    if (found == by_id_.end()) {
        return std::nullopt;
    }
    return found->second;
}

namespace flawed {

Customer find_or_unknown(const CustomerDirectory& customers, std::string_view id) {
    return customers.find(id).value_or(Customer{"", "(unknown)", 0});
}

}  // namespace flawed
