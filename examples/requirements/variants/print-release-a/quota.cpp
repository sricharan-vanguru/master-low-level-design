#include "quota.hpp"

#include <algorithm>
#include <stdexcept>

namespace variant_a {

namespace {
int checked(int monthly_pages) {
    if (monthly_pages < 0) throw std::invalid_argument("a quota cannot be negative");
    return monthly_pages;
}
}  // namespace

QuotaAccount::QuotaAccount(int monthly_pages) : monthly_pages_(checked(monthly_pages)) {}

int QuotaAccount::remaining() const { return std::max(0, monthly_pages_ - used_pages_); }

bool QuotaAccount::try_charge(int pages) {
    if (pages < 0 || pages > remaining()) return false;
    used_pages_ += pages;
    return true;
}

void QuotaAccount::set_monthly_pages(int monthly_pages) { monthly_pages_ = checked(monthly_pages); }

Quotas::Quotas(int default_monthly_pages) : default_pages_(checked(default_monthly_pages)) {}

QuotaAccount& Quotas::account_for(const UserId& user) {
    return accounts_.try_emplace(user, default_pages_).first->second;
}

}  // namespace variant_a
