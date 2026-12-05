#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "lld_test.hpp"
#include "registry.hpp"

namespace {

class Echo final : public report_api::ReportPlugin {
public:
    std::string render(const report_api::Roster& roster) const override { return roster.course; }
};

report_api::PluginInfo echo(std::string name, int api_version) {
    return {std::move(name), api_version, [] { return std::make_unique<Echo>(); }};
}

}  // namespace

// [snippet:registry-tests]
// These tests use a fake plugin, Echo (defined above), whose render just
// returns the course code. echo(name, version) builds a PluginInfo for
// it, so each test chooses the name and the version it needs.

// Sets up: one plugin at the current version. Proves: it is accepted with
// the expected message, find returns it by name, and an unknown name
// gives nullptr.
LLD_TEST(an_accepted_plugin_can_be_found_by_name) {
    host::Registry registry;
    const host::Registry::Registration added = registry.add(echo("echo", report_api::version));
    LLD_CHECK(added.accepted);
    LLD_CHECK_EQ(added.message, std::string{"accepted echo (API 2)"});
    LLD_CHECK(registry.find("echo") != nullptr);
    LLD_CHECK(registry.find("other") == nullptr);
}

// Sets up: the same name registered twice. Proves: the second add is
// refused and says why. The first add's result is not needed here.
LLD_TEST(a_second_plugin_with_the_same_name_is_refused) {
    host::Registry registry;
    registry.add(echo("echo", 2));
    const host::Registry::Registration again = registry.add(echo("echo", 2));
    LLD_CHECK(!again.accepted);
    LLD_CHECK_EQ(again.message, std::string{"refused echo: the name is already taken"});
}

// Sets up: one plugin one version too new (3), and one too old (0).
// Proves: both are refused, neither factory ran, and the registry is
// still empty.
LLD_TEST(a_version_outside_the_supported_range_is_refused_before_it_is_created) {
    host::Registry registry;
    bool created = false;
    // The factory captures `created` by reference ([&created]), so if
    // anything calls it, the test's own variable becomes true. The copy
    // of `newer` that add receives still refers to the same variable.
    report_api::PluginInfo newer{"newer", report_api::version + 1, [&created] {
                                     created = true;
                                     return std::make_unique<Echo>();
                                 }};
    LLD_CHECK(!registry.add(newer).accepted);
    LLD_CHECK(!registry.add(echo("older", report_api::oldest_supported - 1)).accepted);
    LLD_CHECK(!created);
    LLD_CHECK(registry.names().empty());
}

// Sets up: a factory that throws a std::runtime_error, then a good
// plugin. Proves: the refusal includes the exception's text, and the good
// plugin is still accepted afterwards, alone in the registry.
LLD_TEST(a_plugin_that_fails_to_start_is_refused_and_the_rest_still_load) {
    host::Registry registry;
    const host::Registry::Registration broken = registry.add(
        {"broken", 2, []() -> std::unique_ptr<report_api::ReportPlugin> {
             throw std::runtime_error("no template file");
         }});
    registry.add(echo("echo", 2));
    LLD_CHECK_EQ(broken.message, std::string{"refused broken: it failed to start: no template file"});
    LLD_CHECK(registry.names() == std::vector<std::string>{"echo"});
}

// Sets up: a factory that throws an int, which is not a std::exception.
// Proves: the catch (...) branch refuses it, with no exception text.
LLD_TEST(a_factory_that_throws_anything_is_refused) {
    host::Registry registry;
    const host::Registry::Registration odd =
        registry.add({"odd", 2, []() -> std::unique_ptr<report_api::ReportPlugin> { throw 42; }});
    LLD_CHECK_EQ(odd.message, std::string{"refused odd: it failed to start"});
}
// [/snippet:registry-tests]
