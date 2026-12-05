#include "commands.hpp"

#include <charconv>
#include <vector>

namespace app {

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

std::string rest_after(const std::vector<std::string_view>& words, std::size_t first) {
    std::string text;
    for (std::size_t i = first; i < words.size(); ++i) {
        if (i != first) text += ' ';
        text += words[i];
    }
    return text;
}

}  // namespace

std::string run_command(Registry& registry, std::string_view line) {
    const std::vector<std::string_view> words = split(line);
    if (words.empty()) return "refused: empty command";
    const std::string_view command = words[0];
    if (command == "course" && words.size() >= 4) {
        int capacity = 0;
        const std::string_view text = words[2];
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), capacity);
        if (error != std::errc{} || end != text.data() + text.size()) {
            return "refused: a course needs at least one seat";
        }
        return registry.add_course(words[1], capacity, rest_after(words, 3));
    }
    if (command == "student" && words.size() == 2) return registry.add_student(words[1]);
    if (command == "enroll" && words.size() == 3) return registry.enroll(words[1], words[2]);
    if (command == "drop" && words.size() == 3) return registry.drop(words[1], words[2]);
    if (command == "load" && words.size() == 2) return registry.load(words[1]);
    if (command == "report" && words.size() == 2) return registry.report(words[1]);
    return "refused: unknown command " + std::string{line};
}

}  // namespace app
