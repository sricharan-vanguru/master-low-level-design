#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "before.hpp"
#include "families.hpp"
#include "lld_test.hpp"
#include "screens.hpp"
#include "settings.hpp"
#include "widget_factory.hpp"

// Helpers for the tests below, private to this file (an unnamed namespace).
namespace {
// The default settings: usage_reports false, auto_update true.
const Settings defaults{};

// rfind(prefix, 0) searches backwards starting at index 0, so it can only
// find prefix at the very start; it returns 0 exactly when text begins
// with prefix.

bool starts_with(const std::string& text, const std::string& prefix) {
    return text.rfind(prefix, 0) == 0;
}

// Splits a rendered screen into its lines. Each widget's line ends in
// '\n', so every line is pushed when its newline is reached; text after a
// last newline would be dropped, but rendered screens have none.
std::vector<std::string> lines_of(const std::string& text) {
    std::vector<std::string> lines;
    std::string line;
    for (const char c : text) {
        if (c == '\n') {
            lines.push_back(line);
            line.clear();
        } else {
            line += c;
        }
    }
    return lines;
}

// True when every line of a rendered screen looks like HTML, which here
// means it starts with '<'. A text widget starts with '[' instead. (An
// empty screen has no lines, so it counts as all HTML.)
bool all_html(const std::string& screen) {
    for (const std::string& line : lines_of(screen)) {
        if (!starts_with(line, "<")) {
            return false;
        }
    }
    return true;
}
}  // namespace

// [snippet:before-tests]
// The HTML login screen contains a text-mode checkbox.
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) fails, and
// prints both values, unless they are equal. They come from the site's
// small test header, lld_test.hpp. lines_of (split text into lines) and
// all_html (true if every line starts with '<') are small helpers in this
// test file; defaults is a Settings with its default values.
// The test pins down today's behaviour: the HTML login screen's first line
// is the text checkbox, so not every line is HTML, while the HTML settings
// screen, whose author got both branches right, is all HTML.
LLD_TEST(before_the_html_login_screen_mixes_families) {
    const std::string login = before::login_screen(before::Ui::html);
    const std::vector<std::string> lines = lines_of(login);
    LLD_CHECK_EQ(lines.front(), std::string{"[ ] Remember me"});
    LLD_CHECK(!all_html(login));
    LLD_CHECK(all_html(before::settings_screen(before::Ui::html, defaults)));
}
// [/snippet:before-tests]

// [snippet:fake]
// A fake family, so a test can check a screen without real rendering.
// Each fake widget renders as a plain description of what it is, such as
// "button:Save" or "checkbox:on:Beta", which is easy to compare in a test.
// They derive from the real kinds, Button and Checkbox, so a screen
// cannot tell them from real widgets.
class FakeButton final : public Button {
public:
    explicit FakeButton(std::string label) : Button{std::move(label)} {}
    std::string render() const override { return "button:" + label(); }
};

class FakeCheckbox final : public Checkbox {
public:
    FakeCheckbox(std::string label, bool checked) : Checkbox{std::move(label), checked} {}
    std::string render() const override {
        return std::string{"checkbox:"} + (checked() ? "on:" : "off:") + label();
    }
};

// The fake factory: the same two functions as TextWidgets and HtmlWidgets,
// creating fake widgets. Any screen function accepts it, because it takes
// any WidgetFactory.
class FakeWidgets final : public WidgetFactory {
public:
    std::unique_ptr<Button> make_button(std::string label) const override {
        return std::make_unique<FakeButton>(std::move(label));
    }
    std::unique_ptr<Checkbox> make_checkbox(std::string label, bool checked) const override {
        return std::make_unique<FakeCheckbox>(std::move(label), checked);
    }
};
// [/snippet:fake]

// [snippet:tests]
// static_assert checks a fact while the code compiles: if it is false, the
// build fails. std::is_abstract_v<T> is true when T has a pure virtual
// function left, so no object of T itself can be created.
static_assert(std::is_abstract_v<WidgetFactory>);
static_assert(std::is_abstract_v<Button> && std::is_abstract_v<Checkbox>);
static_assert(!std::is_copy_constructible_v<HtmlButton>);  // widgets are owned, not copied

// Draws both screens with the HTML factory and checks that every line is
// HTML; then draws the login screen with the text factory and checks that
// every line starts with '[', as "[ ] Remember me" and "[ Sign in ]" do.
LLD_TEST(every_widget_from_one_factory_belongs_to_that_family) {
    const HtmlWidgets html;
    LLD_CHECK(all_html(settings_screen(html, defaults).render()));
    LLD_CHECK(all_html(login_screen(html).render()));

    const TextWidgets text;
    for (const std::string& line : lines_of(login_screen(text).render())) {
        LLD_CHECK(starts_with(line, "["));
    }
}

// With the fake factory, the rendered screen is a list of what the screen
// asked for: which kinds, in which order, with which labels and states.
// usage_reports is true and auto_update false, so the first checkbox is
// on and the second off. Proves NFR-1: no real text or HTML is involved.
LLD_TEST(a_screen_asks_for_kinds_and_the_factory_decides_the_look) {
    const FakeWidgets fake;
    const Settings settings{.usage_reports = true, .auto_update = false};
    LLD_CHECK_EQ(settings_screen(fake, settings).render(),
                 std::string{"checkbox:on:Send usage reports\n"
                             "checkbox:off:Install updates automatically\n"
                             "button:Save\n"});
}

// The same request to each factory gives each family's own look.
// make_button returns a std::unique_ptr; ->render() calls through it. The
// temporary pointer deletes its widget at the end of the statement.
LLD_TEST(each_family_renders_its_widgets_its_own_way) {
    const TextWidgets text;
    const HtmlWidgets html;
    LLD_CHECK_EQ(text.make_button("Save")->render(), std::string{"[ Save ]"});
    LLD_CHECK_EQ(html.make_button("Save")->render(), std::string{"<button>Save</button>"});
    LLD_CHECK_EQ(text.make_checkbox("Dark mode", true)->render(), std::string{"[x] Dark mode"});
    LLD_CHECK_EQ(html.make_checkbox("Dark mode", false)->render(),
                 std::string{"<label><input type=\"checkbox\"> Dark mode</label>"});
}

// toggle() belongs to the Checkbox kind, so it can be called on the
// std::unique_ptr<Checkbox> without knowing the family. HtmlWidgets{} is a
// temporary factory that is gone after the first line; the checkbox lives
// on, because a widget keeps no link to the factory that made it.
LLD_TEST(products_keep_their_kind_behaviour_whatever_the_family) {
    const std::unique_ptr<Checkbox> box = HtmlWidgets{}.make_checkbox("Beta", false);
    box->toggle();
    LLD_CHECK(box->checked());
    LLD_CHECK_EQ(box->render(), std::string{"<label><input type=\"checkbox\" checked> Beta</label>"});
}

// & and < > in a label are written as &amp; &lt; &gt;, so the label shows
// as text in a browser instead of breaking the page.
LLD_TEST(html_widgets_escape_their_labels) {
    LLD_CHECK_EQ(HtmlWidgets{}.make_button("Save & <exit>")->render(),
                 std::string{"<button>Save &amp; &lt;exit&gt;</button>"});
}

// widgets_for turns a name into a factory, and refuses an unknown name.
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws an
// exception of that type.
LLD_TEST(the_family_is_chosen_once_by_name) {
    LLD_CHECK_EQ(widgets_for("text")->make_button("OK")->render(), std::string{"[ OK ]"});
    LLD_CHECK_EQ(widgets_for("html")->make_button("OK")->render(),
                 std::string{"<button>OK</button>"});
    LLD_CHECK_THROWS(widgets_for("voice"), std::invalid_argument);
}

// nullptr converts to an empty std::unique_ptr<Widget>, which add refuses
// with std::invalid_argument. The screen is left empty, so it renders as
// the empty string.
LLD_TEST(a_screen_refuses_a_null_widget) {
    Screen screen;
    LLD_CHECK_THROWS(screen.add(nullptr), std::invalid_argument);
    LLD_CHECK_EQ(screen.render(), std::string{});
}
// [/snippet:tests]
