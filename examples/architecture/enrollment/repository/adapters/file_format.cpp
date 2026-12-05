#include "file_format.hpp"

#include <charconv>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace adapters {

namespace {

std::vector<std::string_view> split(std::string_view line) {
    std::vector<std::string_view> words;
    while (!line.empty()) {
        const std::size_t start = line.find_first_not_of(' ');
        if (start == std::string_view::npos) break;
        line.remove_prefix(start);
        const std::size_t end = line.find(' ');
        words.push_back(line.substr(0, end));
        line.remove_prefix(end == std::string_view::npos ? line.size() : end);
    }
    return words;
}

template <typename Ids>
void write_ids(std::ostream& out, std::string_view label, const Ids& ids) {
    out << label;
    for (const auto& id : ids) out << ' ' << id.text();
    out << '\n';
}

[[noreturn]] void refuse(std::size_t line_number, const std::string& why) {
    throw std::runtime_error{"line " + std::to_string(line_number) + ": " + why};
}

template <typename Id>
Id parse_or_refuse(std::string_view text, std::size_t line_number) {
    const std::optional<Id> parsed = Id::parse(text);
    if (!parsed) refuse(line_number, "bad id " + std::string{text});
    return *parsed;
}

}  // namespace

void write_tables(std::ostream& out, const Tables& tables) {
    for (const auto& [code, course] : tables.courses) {
        out << "course " << code.text() << ' ' << course.capacity() << ' ' << course.title() << '\n';
        write_ids(out, "seated", course.seated());
        write_ids(out, "waiting", course.waitlist());
    }
    for (const auto& [id, load] : tables.loads) write_ids(out, "load " + id.text(), load.courses());
}

// [snippet:read]
// Reads one line at a time and decides what it is from its first word.
// Helpers defined above this region: split cuts a line into words (views
// into `line`, not copies); parse_or_refuse<Id> parses an id or throws
// naming the line; refuse(number, why) always throws std::runtime_error
// with "line N: why". The function builds a local Tables and returns it
// only when every line was accepted.
Tables read_tables(std::istream& in) {
    Tables tables;
    // A pointer to the course most recently read, so that the seated and
    // waiting lines below it know where to go. nullptr until the first
    // course line: a seated line before any course is "not understood".
    // Pointing into a std::map is safe here: adding more entries to a map
    // never moves the existing ones.
    domain::Course* current = nullptr;  // the course the seated and waiting lines belong to
    std::string line;
    // getline reads the next line into `line` and is false at the end of
    // the input; `number` counts lines from 1 for the error messages.
    for (std::size_t number = 1; std::getline(in, line); ++number) {
        // `words` views the text in `line`, so it is used only in this pass,
        // before the next getline overwrites `line`.
        const std::vector<std::string_view> words = split(line);
        if (words.empty()) continue;
        if (words[0] == "course" && words.size() >= 3) {
            const auto code = parse_or_refuse<domain::CourseCode>(words[1], number);
            // std::from_chars reads an int from the characters of words[2].
            // It returns where it stopped (`end`) and an error code; the
            // capacity is accepted only if there was no error, every
            // character was used (so "2x" is refused), and it is at least 1.
            int capacity = 0;
            const auto [end, error] =
                std::from_chars(words[2].data(), words[2].data() + words[2].size(), capacity);
            if (error != std::errc{} || end != words[2].data() + words[2].size() || capacity < 1) {
                refuse(number, "bad capacity");
            }
            // The title is the rest of the line; the words are views into it.
            // Subtracting two pointers into the same text gives the offset
            // of the capacity word in `line`; adding its length and 1 (the
            // space after it) gives where the title starts. For
            // "course CS101 2 Software Design" that is 13 + 1 + 1 = 15.
            // No title after the capacity gives an empty title.
            const auto title_at =
                static_cast<std::size_t>(words[2].data() - line.data()) + words[2].size() + 1;
            std::string title = title_at < line.size() ? line.substr(title_at) : std::string{};
            // emplace adds the entry only if the code is new. It returns a
            // pair, unpacked here: `where` points at the entry with that
            // code, and `added` says whether this call made it.
            const auto [where, added] =
                tables.courses.emplace(code, domain::Course{code, std::move(title), capacity});
            if (!added) refuse(number, "course " + code.text() + " appears twice");
            current = &where->second;  // later seated/waiting lines fill this course
        } else if ((words[0] == "seated" || words[0] == "waiting") && current != nullptr) {
            // Replay the enrollments in order: seats fill first, then the
            // waitlist, so the root rebuilds the same state and checks it.
            // Every id on a "seated" line must be seated by enroll, and every
            // id on a "waiting" line must be waitlisted. Any other answer is
            // a broken rule: more seated than the capacity (enroll says
            // waitlisted), a student waiting while a seat is free (enroll
            // says seated), or the same student twice (already_in_course).
            const auto expected =
                words[0] == "seated" ? domain::JoinResult::seated : domain::JoinResult::waitlisted;
            // From 1, because words[0] is the label.
            for (std::size_t i = 1; i < words.size(); ++i) {
                const auto student = parse_or_refuse<domain::StudentId>(words[i], number);
                if (current->enroll(student) != expected) refuse(number, "breaks the course's rules");
            }
            // enroll recorded an event per student; take them and drop the
            // result, so a later take_events does not report them as new.
            current->take_events();  // rebuilding is not news
        } else if (words[0] == "load" && words.size() >= 2) {
            // The same replay for a load: join each listed course through the
            // root. A fourth course (at_limit) or a repeated one
            // (already_joined) is refused; both are reported as
            // "breaks the limit".
            const auto student = parse_or_refuse<domain::StudentId>(words[1], number);
            domain::StudentLoad load{student};
            for (std::size_t i = 2; i < words.size(); ++i) {
                const auto code = parse_or_refuse<domain::CourseCode>(words[i], number);
                if (load.join(code) != domain::LoadResult::joined) refuse(number, "breaks the limit");
            }
            // The load is complete, so it is moved into the map. .second is
            // the "was it added" flag of the pair emplace returns.
            if (!tables.loads.emplace(student, std::move(load)).second) {
                refuse(number, "student " + student.text() + " appears twice");
            }
        } else {
            // Anything else: an unknown first word, too few words, or a
            // seated or waiting line before any course line.
            refuse(number, "not understood");
        }
    }
    return tables;  // every line was accepted
}
// [/snippet:read]

}  // namespace adapters
