#include "quota.hpp"

namespace print_release {

bool QuotaAccount::try_charge(int pages) {
    if (pages > remaining()) return false;
    used_pages_ += pages;
    return true;
}

QuotaAccount& Quotas::account_for(const UserId& user) {
    return accounts_.try_emplace(user, default_pages_).first->second;
}

}  // namespace print_release
