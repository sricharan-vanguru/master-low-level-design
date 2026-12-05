#include "account.hpp"

namespace billing {

// std::set::insert returns a pair whose .second is false when the id was
// already in the set; then the charge is a repeat and nothing is added.
bool Account::charge(const std::string& charge_id, int amount) {
    if (!taken_.insert(charge_id).second) return false;
    owed_ += amount;
    return true;
}

}  // namespace billing
