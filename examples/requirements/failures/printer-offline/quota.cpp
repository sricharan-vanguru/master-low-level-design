#include "quota.hpp"

#include <stdexcept>

namespace print_release {

QuotaAccount::QuotaAccount(int monthly_pages) : monthly_pages_(monthly_pages) {
    if (monthly_pages < 0) throw std::invalid_argument("a quota cannot be negative");
}

bool QuotaAccount::try_charge(int pages) {
    if (pages < 0 || pages > remaining()) return false;
    used_pages_ += pages;
    return true;
}

void QuotaAccount::refund(int pages) {
    if (pages < 0 || pages > used_pages_) throw std::logic_error("refund larger than the pages used");
    used_pages_ -= pages;
}

void QuotaAccount::grant_extra(int pages) {
    if (pages < 0) throw std::invalid_argument("extra pages cannot be negative");
    extra_pages_ += pages;
}

QuotaAccount& Quotas::account_for(const UserId& user) {
    return accounts_.try_emplace(user, default_pages_).first->second;
}

}  // namespace print_release
