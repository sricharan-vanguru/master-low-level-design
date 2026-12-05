#include "console_controller.hpp"

#include <charconv>
#include <optional>
#include <sstream>
#include <system_error>
#include <vector>

#include "console_presenter.hpp"

namespace console {

namespace {

using Words = std::vector<std::string>;

Words split(std::string_view line) {
    Words words;
    std::istringstream in{std::string{line}};
    for (std::string word; in >> word;) words.push_back(word);
    return words;
}

// The words from `first` on, joined by single spaces.
std::string join_from(const Words& words, std::size_t first) {
    std::string text;
    for (std::size_t i = first; i < words.size(); ++i) {
        if (i > first) text += ' ';
        text += words[i];
    }
    return text;
}

std::optional<int> whole_number(const std::string& text) {
    int value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size()) return std::nullopt;
    return value;
}

}  // namespace

// [snippet:run]
// One command line in, one reply out. The steps for every command are the
// same: split the line into words, check the word count (and, for course,
// that the capacity is a number), build the request model, call one input
// boundary, and pass its response to the matching present overload.
// Bad syntax is refused here, before any use case is called.
std::string ConsoleController::run(std::string_view line) {
    // split (a helper earlier in this file) breaks the line at spaces:
    // "enroll S1 CS101" becomes {"enroll", "S1", "CS101"}.
    const Words words = split(line);
    if (words.empty()) return refuse_empty();
    // A reference to the first word, so it is not copied.
    const std::string& command = words[0];

    if (command == "course") {
        // course needs a code, a capacity, and at least one word of title.
        if (words.size() < 4) return refuse_usage("course <code> <capacity> <title>");
        // whole_number (a helper in this file) gives an empty optional for
        // text that is not entirely a number, such as "2x".
        const std::optional<int> capacity = whole_number(words[2]);
        if (!capacity) return refuse_bad_capacity();  // the controller knows the syntax
        // The braces build an AddCourseRequest {code, capacity, title}.
        // *capacity takes the int out of the optional; join_from(words, 3)
        // glues the title words back together: "Software Design".
        // execute returns an AddCourseResponse, so the present overload for
        // that type is the one called.
        return present(inputs_.add_course.execute({words[1], *capacity, join_from(words, 3)}));
    }
    if (command == "student") {
        // The name may be several words: everything after the id.
        if (words.size() < 3) return refuse_usage("student <id> <name>");
        return present(inputs_.add_student.execute({words[1], join_from(words, 2)}));
    }
    if (command == "enroll") {
        // Exactly three words: the command, a student id, a course code.
        // {words[1], words[2]} builds the EnrollRequest {student, course}.
        if (words.size() != 3) return refuse_usage("enroll <student> <course>");
        return present(inputs_.enroll.execute({words[1], words[2]}));
    }
    if (command == "drop") {
        if (words.size() != 3) return refuse_usage("drop <student> <course>");
        return present(inputs_.drop.execute({words[1], words[2]}));
    }
    if (command == "report") {
        if (words.size() != 2) return refuse_usage("report <course>");
        return present(inputs_.report.execute({words[1]}));
    }
    // No branch matched the first word.
    return refuse_unknown(command);
}
// [/snippet:run]

}  // namespace console
