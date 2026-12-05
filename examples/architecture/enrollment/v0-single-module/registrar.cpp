#include "registrar.hpp"

#include <algorithm>
#include <charconv>
#include <iterator>
#include <sstream>
#include <system_error>
#include <utility>

namespace {

std::vector<std::string> split(std::string_view line) {
    std::vector<std::string> words;
    std::istringstream in{std::string{line}};
    for (std::string word; in >> word;) words.push_back(word);
    return words;
}

// The words from `first` on, joined by single spaces.
std::string join_from(const std::vector<std::string>& words, std::size_t first) {
    std::string text;
    for (std::size_t i = first; i < words.size(); ++i) {
        if (i > first) text += ' ';
        text += words[i];
    }
    return text;
}

}  // namespace

Registrar::Registrar(std::ostream& notifications) : notifications_{notifications} {}

// [snippet:run]
// The front door: turns one line of text into a reply. It splits the line
// on spaces into words, looks at the first word, and hands the whole word
// list to the matching handler. Each `if` returns at once, so only one
// handler runs. A blank line or an unknown first word is refused, never
// thrown. "enroll S1 CS101" becomes {"enroll", "S1", "CS101"} and goes to
// enroll().
std::string Registrar::run(std::string_view line) {
    const std::vector<std::string> words = split(line);
    // Check before reading words[0]: indexing an empty vector is undefined.
    if (words.empty()) return "refused: empty command";
    // A const reference is just another name for words[0]; no copy is made.
    const std::string& command = words[0];
    if (command == "course") return add_course(words);
    if (command == "student") return add_student(words);
    if (command == "enroll") return enroll(words);
    if (command == "drop") return drop(words);
    if (command == "report") return report(words);
    return "refused: unknown command " + command;
}
// [/snippet:run]

std::string Registrar::add_course(const std::vector<std::string>& words) {
    if (words.size() < 4) return "refused: usage: course <code> <capacity> <title>";
    const std::string& code = words[1];
    const std::string& text = words[2];
    int capacity = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), capacity);
    if (error != std::errc{} || end != text.data() + text.size() || capacity < 1) {
        return "refused: capacity must be a whole number of at least 1";
    }
    if (courses_.contains(code)) return "refused: course " + code + " already exists";
    courses_.emplace(code, Course{join_from(words, 3), capacity, {}, {}});
    return "ok: course " + code + " added";
}

std::string Registrar::add_student(const std::vector<std::string>& words) {
    if (words.size() < 3) return "refused: usage: student <id> <name>";
    const std::string& id = words[1];
    if (students_.contains(id)) return "refused: student " + id + " already exists";
    students_.emplace(id, join_from(words, 2));
    return "ok: student " + id + " added";
}

// [snippet:enroll]
// Handles "enroll <student> <course>". The result is one reply string:
// "ok: ... enrolled", "ok: ... waitlisted (position 2)", or a "refused:"
// reason. A refused command changes nothing, because every check comes
// before the first change. Four jobs are mixed in one body, marked by the
// "..." comments: reading the command, finding the data, applying the rules,
// and telling the student.
std::string Registrar::enroll(const std::vector<std::string>& words) {
    // Reading the command...
    // Exactly three words: the command, a student id, a course code.
    if (words.size() != 3) return "refused: usage: enroll <student> <course>";
    const std::string& student = words[1];
    const std::string& code = words[2];

    // ...finding the data...
    if (!students_.contains(student)) return "refused: no student " + student;
    // find returns an iterator: either a pointer-like handle to the
    // (code, Course) entry, or courses_.end(), which means "not there".
    const auto found = courses_.find(code);
    if (found == courses_.end()) return "refused: no course " + code;
    // found->second is the Course inside the map. `Course&` is a reference
    // to it, not a copy, so the changes below change the stored course.
    Course& course = found->second;

    // ...applying the rules...
    // A student may hold only one place per course: a seat or a waitlist
    // spot, not both and not twice. std::ranges::find walks the list from
    // the start and returns end() if the id is not in it.
    if (std::ranges::find(course.seated, student) != course.seated.end()) {
        return "refused: " + student + " is already enrolled in " + code;
    }
    if (std::ranges::find(course.waitlist, student) != course.waitlist.end()) {
        return "refused: " + student + " is already on the waitlist for " + code;
    }
    // A free seat? std::ssize gives the size as a signed number, so it can
    // be compared with the int capacity without a signed/unsigned warning.
    if (std::ssize(course.seated) < course.capacity) {
        course.seated.push_back(student);  // copies the id into the course
        // ...and telling the student, all in one function.
        notifications_ << "notify " << student << ": you have a seat in " << code << ' '
                       << course.title << '\n';
        return "ok: " + student + " enrolled in " + code;
    }
    // No seat left: join the back of the waitlist. The position is the new
    // length of the waitlist, so the first student to wait is number 1.
    course.waitlist.push_back(student);
    const std::string position = std::to_string(course.waitlist.size());
    notifications_ << "notify " << student << ": you are number " << position
                   << " on the waitlist for " << code << ' ' << course.title << '\n';
    return "ok: " + student + " waitlisted for " + code + " (position " + position + ")";
}
// [/snippet:enroll]

std::string Registrar::drop(const std::vector<std::string>& words) {
    if (words.size() != 3) return "refused: usage: drop <student> <course>";
    const std::string& student = words[1];
    const std::string& code = words[2];
    const auto found = courses_.find(code);
    if (found == courses_.end()) return "refused: no course " + code;
    Course& course = found->second;

    if (const auto seat = std::ranges::find(course.seated, student); seat != course.seated.end()) {
        course.seated.erase(seat);
        if (course.waitlist.empty()) return "ok: " + student + " dropped " + code;
        // Moving the id cannot throw, and the vector has room after the
        // erase, so the seat and the waitlist change together.
        course.seated.push_back(std::move(course.waitlist.front()));
        course.waitlist.pop_front();
        const std::string& next = course.seated.back();
        notifications_ << "notify " << next << ": a seat opened; you are enrolled in " << code
                       << ' ' << course.title << '\n';
        return "ok: " + student + " dropped " + code + "; " + next + " moved from the waitlist";
    }
    if (const auto place = std::ranges::find(course.waitlist, student);
        place != course.waitlist.end()) {
        course.waitlist.erase(place);
        return "ok: " + student + " left the waitlist for " + code;
    }
    return "refused: " + student + " is not enrolled in or waiting for " + code;
}

std::string Registrar::report(const std::vector<std::string>& words) const {
    if (words.size() != 2) return "refused: usage: report <course>";
    const auto found = courses_.find(words[1]);
    if (found == courses_.end()) return "refused: no course " + words[1];
    const Course& course = found->second;

    // Every id in a course was registered, and students are never removed.
    const auto names = [this](const auto& ids) {
        if (ids.empty()) return std::string{"(none)"};
        std::string text;
        for (const std::string& id : ids) {
            if (!text.empty()) text += ", ";
            text += id + ' ' + students_.at(id);
        }
        return text;
    };
    std::ostringstream out;
    out << "ok: " << found->first << ' ' << course.title << ", " << course.seated.size() << '/'
        << course.capacity << " seats taken\n"
        << "  seated: " << names(course.seated) << '\n'
        << "  waitlist: " << names(course.waitlist);
    return out.str();
}
