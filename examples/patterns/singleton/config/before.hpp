#pragma once

#include <string_view>

#include "cart.hpp"
#include "settings.hpp"

namespace before {

// [snippet:singleton]
// The one configuration object in the program, written as a Singleton.
// Three things together make "only one" true: the constructor is private
// (nobody outside can make a Config), copying is deleted (nobody can
// duplicate the one there is), and instance() is the only way to reach it.
// `final` means no class can inherit from Config either.
class Config final {
public:
    // `static` means "belongs to the class, not to an object", so it is
    // called as Config::instance() with no Config in hand. It returns a
    // reference (Config&), never a copy: every caller gets the same object.
    static Config& instance();  // created on the first call

    // `= delete` removes the copy constructor and copy assignment, so a
    // line such as `Config copy = Config::instance();` does not compile.
    Config(const Config&) = delete;
    Config& operator=(const Config&) = delete;

    // Replaces every setting. A singleton cannot take constructor
    // arguments from its callers, so the settings arrive later, here.
    // parse_settings builds a fresh ShopSettings from the text (defaults
    // for anything the text does not mention), which is then assigned over
    // the old one. If the text is bad, parse_settings throws
    // std::invalid_argument before the assignment, so the old settings stay.
    void load(std::string_view text) { settings_ = parse_settings(text); }
    // A read-only reference to the settings inside the one Config. It
    // stays valid for the whole program, but a later load() changes what
    // it refers to.
    const ShopSettings& settings() const { return settings_; }

private:
    // Private, so only Config's own members (here, instance()) can create
    // a Config. `= default` asks for the ordinary constructor, which gives
    // settings_ the default values written in ShopSettings.
    Config() = default;
    ShopSettings settings_;
};
// [/snippet:singleton]

// [snippet:before-checkout]
// The price of a cart in cents: subtotal, plus tax, plus shipping.
// The signature says nothing about tax or shipping: the settings it needs
// are fetched inside the function, from the singleton.
int total_cents(const Cart& cart);
// [/snippet:before-checkout]

}  // namespace before
