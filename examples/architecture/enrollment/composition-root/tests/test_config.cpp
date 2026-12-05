#include <optional>
#include <string_view>
#include <vector>

#include "config.hpp"
#include "lld_test.hpp"

// [snippet:config-tests]
// Configuration is plain data, so it is tested without building any App.
// A brace list such as {"--notify=none"} becomes the vector of string_view
// arguments that parse_config takes; {} is an empty vector, as if the
// program were run with no arguments. `config->notifier` reads a member of
// the Config inside the optional.
//
// No arguments: proves a Config is returned, holding the default (stream).
LLD_TEST(no_arguments_mean_the_default_configuration) {
    const std::optional<app::Config> config = app::parse_config({});
    LLD_CHECK(config.has_value());
    LLD_CHECK(config->notifier == app::NotifierChoice::stream);
}

// One known argument: proves --notify=none selects the silent notifier.
LLD_TEST(the_notifier_can_be_turned_off) {
    const std::optional<app::Config> config = app::parse_config({"--notify=none"});
    LLD_CHECK(config.has_value());
    LLD_CHECK(config->notifier == app::NotifierChoice::none);
}

// An unknown value, and a known one followed by an unknown word: both
// return an empty optional, so one bad argument refuses the whole line.
LLD_TEST(an_unknown_argument_is_refused) {
    LLD_CHECK(!app::parse_config({"--notify=email"}).has_value());
    LLD_CHECK(!app::parse_config({"--notify=none", "extra"}).has_value());
}
// [/snippet:config-tests]
