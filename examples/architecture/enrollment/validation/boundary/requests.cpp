#include "requests.hpp"

#include <algorithm>
#include <charconv>
#include <system_error>
#include <functional>
#include <initializer_list>
#include <map>
#include <optional>

namespace boundary {

namespace {

// Short names for the two types used everywhere below. std::less<> as the
// map's third argument lets find take a std::string_view directly,
// without building a std::string just to look a name up.
using Problems = std::vector<api::FieldProblem>;
using Fields = std::map<std::string, std::string, std::less<>>;

// [snippet:fields]
// Splits "a=1&b=2" into named fields. A name the request type does not
// have, or a name given twice, is a problem: the contract says which
// fields exist, and a typo should not be silently ignored.
// Inputs: the query text, the field names this request type allows (a
// brace list such as {"code", "title", "capacity"}), and the list to add
// problems to, passed by reference so the caller sees what was added.
// Result: a map from name to value text, with each allowed name at most
// once. Values are not checked here; the functions below do that.
Fields split_fields(std::string_view query, std::initializer_list<std::string_view> names,
                    Problems& problems) {
    Fields fields;
    // Each turn cuts one "name=value" part off the front of query, until
    // nothing is left. query is a string_view, so cutting only moves the
    // view's start; the caller's text is never copied or changed.
    while (!query.empty()) {
        // find gives std::string_view::npos (a huge number) when there is
        // no '&'; std::min turns that into "the rest of the text".
        const std::size_t end = std::min(query.find('&'), query.size());
        const std::string_view part = query.substr(0, end);
        // Drop the part and its '&'. On the last part there is no '&', and
        // end + 1 would be one past the end, so std::min stops at the end.
        query.remove_prefix(std::min(end + 1, query.size()));
        // The same trick for '=': a part with no '=', such as "title",
        // gets the whole part as its name and an empty value.
        const std::size_t equals = std::min(part.find('='), part.size());
        // Copies, because the map keeps them after query is gone.
        const std::string name{part.substr(0, equals)};
        const std::string value{part.substr(std::min(equals + 1, part.size()))};
        if (std::find(names.begin(), names.end(), name) == names.end()) {
            // Not a field of this request: "room", a typo such as "cours",
            // or "" from an empty part between two '&'.
            problems.push_back({name, "unknown_field"});
        } else if (!fields.emplace(name, value).second) {
            // emplace adds the pair only if the name is not in the map yet,
            // and returns a pair whose .second says whether it did. false
            // means a second value for the same name: the first one is
            // kept, and the repeat is reported.
            problems.push_back({name, "repeated"});
        }
    }
    return fields;
}

// The field's text, or nullptr after recording why there is none.
// A field that is absent is "missing"; one given as "title=" is "empty".
// The pointer points into `fields`: it is valid only while that map
// exists and that entry is not erased, which holds in the callers below, where the
// map is a const local that outlives every use of the pointer. A pointer
// (not a copy) is returned so a field is never copied just to be read.
const std::string* required(const Fields& fields, std::string_view name, Problems& problems) {
    const auto found = fields.find(name);  // an iterator to the entry, or fields.end()
    // `||` stops early: found->second is only read when found is a real entry.
    if (found == fields.end() || found->second.empty()) {
        problems.push_back({std::string{name}, found == fields.end() ? "missing" : "empty"});
        return nullptr;
    }
    return &found->second;  // the address of the value text inside the map
}
// [/snippet:fields]

// [snippet:field-values]
// A whole number that uses all of the text: "12abc", "1.5", " 7", and
// "+7" are refused; "-1" is read, and left to the range checks.
// Result: the number, or std::nullopt after adding exactly one problem
// (missing, empty, out_of_range, or not_a_whole_number) for this field.
std::optional<int> int_field(const Fields& fields, std::string_view name, Problems& problems) {
    const std::string* text = required(fields, name, problems);
    if (text == nullptr) return std::nullopt;  // required already said why
    int value = 0;
    const char* last = text->data() + text->size();  // one past the last character
    // std::from_chars reads digits (and a leading '-') from the start and
    // never throws. It returns where it stopped and an error code;
    // `const auto [end, error]` names the two (a structured binding).
    const auto [end, error] = std::from_chars(text->data(), last, value);
    // A number too big for an int, such as "99999999999".
    if (error == std::errc::result_out_of_range) {
        problems.push_back({std::string{name}, "out_of_range"});
        return std::nullopt;
    }
    // No number at the start ("two", " 7", "+7"), or text left over after
    // it ("12abc" stops at 'a', "1.5" at '.'). std::errc{} means no error.
    if (error != std::errc{} || end != last) {
        problems.push_back({std::string{name}, "not_a_whole_number"});
        return std::nullopt;
    }
    return value;
}

// The value object owns its format; the boundary asks it, rather than
// keeping a second copy of the rule.
// A template, so one function serves both id types: the caller names the
// type, as in id_field<domain::CourseCode>(...), and Id::parse becomes
// CourseCode::parse. Result: the id, or std::nullopt after adding one
// problem: missing, empty, or bad_format.
template <typename Id>
std::optional<Id> id_field(const Fields& fields, std::string_view name, Problems& problems) {
    const std::string* text = required(fields, name, problems);
    if (text == nullptr) return std::nullopt;
    std::optional<Id> id = Id::parse(*text);  // *text: the string the pointer points at
    if (!id) problems.push_back({std::string{name}, "bad_format"});
    return id;  // empty or not, the caller gets parse's answer
}
// [/snippet:field-values]

}  // namespace

// [snippet:check-create]
// Every syntactic check for "create a course", in a fixed order: unknown
// and repeated fields first (split_fields), then code, title, and
// capacity. Each check adds to the same problems list and does not stop
// the others, so one reply can list every mistake.
Checked<CreateCourse> check_create_course(std::string_view query) {
    Problems problems;
    // fields is const and lives until the function returns, so the
    // pointers that required hands out below stay valid.
    const Fields fields = split_fields(query, {"code", "title", "capacity"}, problems);

    const std::optional<domain::CourseCode> code =
        id_field<domain::CourseCode>(fields, "code", problems);

    const std::string* title = required(fields, "title", problems);
    if (title != nullptr && title->size() > max_title_length) {
        problems.push_back({"title", "too_long"});
    }

    const std::optional<int> capacity = int_field(fields, "capacity", problems);
    if (capacity && *capacity < 1) {
        // Course's own rule, pre-checked here so the client hears which
        // field is wrong; the constructor still enforces it.
        problems.push_back({"capacity", "below_1"});
    }

    // Every problem is reported at once, so the client can fix them all.
    // The list becomes the variant's second kind of value.
    if (!problems.empty()) return problems;
    // No problems means every check above succeeded, and each one adds a
    // problem whenever it fails, so code and capacity hold values and
    // title is not nullptr. That is what makes the three `*` safe here.
    // *title copies the title text into the command.
    return CreateCourse{*code, *title, *capacity};
}
// [/snippet:check-create]

Checked<Enroll> check_enroll(std::string_view query) {
    Problems problems;
    const Fields fields = split_fields(query, {"student", "course"}, problems);
    const std::optional<domain::StudentId> student =
        id_field<domain::StudentId>(fields, "student", problems);
    const std::optional<domain::CourseCode> course =
        id_field<domain::CourseCode>(fields, "course", problems);
    if (!problems.empty()) return problems;
    return Enroll{*student, *course};
}

}  // namespace boundary
