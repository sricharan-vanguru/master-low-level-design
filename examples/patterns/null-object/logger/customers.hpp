#pragma once

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>

// [snippet:customers]
// One customer: a unique id (such as "ana"), a display name, and the
// discount they get on every order. A plain struct of values: copying a
// Customer copies all three fields.
struct Customer {
    std::string id;
    std::string name;
    int discount_percent = 0;  // 0 to 100

    // `= default` asks the compiler to write ==: two customers are equal
    // when id, name, and discount are all equal. The tests rely on it.
    bool operator==(const Customer&) const = default;
};

// Every known customer, looked up by id. It owns its customers by value
// inside a map, so nothing here is borrowed.
class CustomerDirectory {
public:
    // Stores a customer. Takes the Customer by value and then moves it
    // into the map, so a caller passing a temporary pays for no copy of
    // the name; only the id is copied, to be the map's key. Throws
    // std::invalid_argument for an empty or repeated id, or a discount
    // outside 0 to 100.
    void add(Customer customer);

    // A copy of the customer, or std::nullopt if there is no such id.
    // The optional return type puts "maybe missing" in the type itself,
    // so a caller cannot use the result as a Customer without checking.
    std::optional<Customer> find(std::string_view id) const;

private:
    // Sorted by id. std::less<> (with empty angle brackets) lets find
    // compare a std::string_view against the std::string keys directly,
    // without first building a std::string from the id.
    std::map<std::string, Customer, std::less<>> by_id_;
};
// [/snippet:customers]

namespace flawed {

// [snippet:null-customer]
// A Null Object where "nothing" is a real answer: an unknown id returns
// a customer named "(unknown)" with no discount, and nothing says so.
// The flaw is in the return type: it is a plain Customer, not an
// optional, so the caller cannot tell a real customer from the invented
// one (whose id is the empty string) without comparing fields by hand.
Customer find_or_unknown(const CustomerDirectory& customers, std::string_view id);
// [/snippet:null-customer]

}  // namespace flawed
