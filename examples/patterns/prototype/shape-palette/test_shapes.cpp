#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <variant>

#include "before.hpp"
#include "lld_test.hpp"
#include "palette.hpp"
#include "shapes.hpp"
#include "values.hpp"

// [snippet:before-tests]
// LLD_TEST(name) defines one test. LLD_CHECK_EQ(actual, expected) fails
// the test, printing both values, unless they are equal, and
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// that type of exception. They come from the site's small test header,
// lld_test.hpp.
// The first test holds a Circle through a Shape& (as the palette would)
// and proves copy_shape makes a Circle with the same values.
LLD_TEST(before_copies_the_kinds_it_was_written_for) {
    const Circle dot{1, 2, 4, "red"};
    const Shape& shape = dot;
    const auto copy = before::copy_shape(shape);
    LLD_CHECK_EQ(copy->describe(), std::string{"red circle r4 at (1,2)"});
}

// A new kind compiles everywhere and fails only when someone copies it.
// copy_shape has no Group branch, so copying an (empty) group throws.
LLD_TEST(before_fails_at_run_time_for_a_newer_kind) {
    const Group group{"callout"};
    const Shape& shape = group;
    LLD_CHECK_THROWS(before::copy_shape(shape), std::logic_error);
}
// [/snippet:before-tests]

// [snippet:tests]
// static_assert checks a condition while the program is compiled: if it
// is false, the build fails. std::is_abstract_v<Shape> is true because
// Shape has pure virtual functions, so nobody can create a plain Shape.
// The second line proves the deleted operator= really is gone.
static_assert(std::is_abstract_v<Shape>);
static_assert(!std::is_copy_assignable_v<Shape>);  // no slicing through a base reference

// LLD_CHECK(condition) fails the test if the condition is false.
// Clone a Label held as a Shape. dynamic_cast to Label* gives nullptr
// unless the copy really is a Label, so the first check proves clone()
// kept the concrete type. .get() gives the raw address a unique_ptr
// holds; different addresses prove the copy is a new object.
LLD_TEST(clone_keeps_the_concrete_type) {
    const std::unique_ptr<Shape> original = std::make_unique<Label>(0, 0, "TODO");
    const auto copy = original->clone();
    LLD_CHECK(dynamic_cast<const Label*>(copy.get()) != nullptr);
    LLD_CHECK(copy.get() != original.get());
}

// Move the copy and check both: only the copy moved.
LLD_TEST(a_clone_is_independent_of_its_original) {
    const std::unique_ptr<Shape> original = std::make_unique<Circle>(0, 0, 4, "red");
    const auto copy = original->clone();
    copy->move_by(5, 5);
    LLD_CHECK_EQ(copy->describe(), std::string{"red circle r4 at (5,5)"});
    LLD_CHECK_EQ(original->describe(), std::string{"red circle r4 at (0,0)"});
}

// A group inside a group: outer holds inner (which holds a circle) and a
// label. Clone outer and move the clone right by 10. Every shape in the
// clone moved, even the circle two levels down, and every shape in the
// original stayed: the copy is deep at every level.
LLD_TEST(cloning_a_group_copies_every_child_at_every_depth) {
    auto inner = std::make_unique<Group>("inner");
    inner->add(std::make_unique<Circle>(0, 0, 1, "blue"));
    Group outer{"outer"};
    outer.add(std::move(inner));
    outer.add(std::make_unique<Label>(2, 0, "hi"));

    const auto copy = outer.clone();
    copy->move_by(10, 0);
    LLD_CHECK_EQ(copy->describe(),
                 std::string{"group outer [group inner [blue circle r1 at (10,0)]; "
                             "label \"hi\" at (12,0)]"});
    LLD_CHECK_EQ(outer.describe(),
                 std::string{"group outer [group inner [blue circle r1 at (0,0)]; "
                             "label \"hi\" at (2,0)]"});
}

// add(nullptr) throws, and the group is left with no children.
LLD_TEST(a_group_refuses_a_null_child) {
    Group group{"g"};
    LLD_CHECK_THROWS(group.add(nullptr), std::invalid_argument);
    LLD_CHECK_EQ(group.size(), std::size_t{0});
}

// Two copies from one preset: moving the first changes neither the
// second nor the preset.
LLD_TEST(palette_makes_independent_copies_of_a_preset) {
    Palette palette;
    palette.add("dot", std::make_unique<Circle>(0, 0, 4, "red"));
    const auto first = palette.make("dot");
    first->move_by(3, 0);
    const auto second = palette.make("dot");
    LLD_CHECK_EQ(second->describe(), std::string{"red circle r4 at (0,0)"});
    LLD_CHECK_EQ(palette.preset("dot").describe(), std::string{"red circle r4 at (0,0)"});
}

// The palette never names a concrete class, so a kind defined after it
// was written, here inside the test, works without changing it.
LLD_TEST(palette_works_with_a_kind_it_has_never_seen) {
    // A local class: defined inside this function, unknown to the rest
    // of the program and to the palette. Its clone() is the usual one
    // line. Its move_by leaves the second parameter unnamed because it
    // does not use it; that keeps the compiler from warning.
    class Arrow final : public Shape {
    public:
        std::unique_ptr<Shape> clone() const override { return std::make_unique<Arrow>(*this); }
        void move_by(int dx, int) override { length_ += dx; }
        std::string describe() const override { return "arrow " + std::to_string(length_); }

    private:
        int length_ = 10;
    };
    Palette palette;
    palette.add("arrow", std::make_unique<Arrow>());
    LLD_CHECK_EQ(palette.make("arrow")->describe(), std::string{"arrow 10"});
}

// Each refused call throws, and none of them adds anything: after an
// empty name, a null preset, a duplicate name, and an unknown name, the
// palette still holds just "dot".
LLD_TEST(palette_rejects_bad_presets_and_unknown_names) {
    Palette palette;
    palette.add("dot", std::make_unique<Circle>(0, 0, 4, "red"));
    LLD_CHECK_THROWS(palette.add("", std::make_unique<Circle>(0, 0, 1, "red")),
                     std::invalid_argument);
    LLD_CHECK_THROWS(palette.add("empty", nullptr), std::invalid_argument);
    LLD_CHECK_THROWS(palette.add("dot", std::make_unique<Circle>(0, 0, 1, "red")),
                     std::invalid_argument);
    LLD_CHECK_THROWS(palette.make("star"), std::invalid_argument);
    LLD_CHECK_EQ(palette.names().size(), std::size_t{1});
}

// The value-type palette. std::get<values::Dot>(item) reads the Dot
// inside the variant (it would throw std::bad_variant_access if the
// item held a Note). Changing the copy's x leaves the preset at 0.
LLD_TEST(value_presets_copy_by_plain_assignment) {
    values::Palette palette;
    palette.add("dot", values::Dot{0, 0, 4, "red"});
    values::Item item = palette.make("dot");
    std::get<values::Dot>(item).x = 7;
    const values::Item again = palette.make("dot");
    LLD_CHECK_EQ(std::get<values::Dot>(again).x, 0);
}
// [/snippet:tests]
