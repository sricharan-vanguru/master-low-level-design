#include "parser.hpp"

#include <cctype>
#include <memory>
#include <utility>

namespace rules {

ParseError::ParseError(const std::string& message, std::size_t position)
    : std::runtime_error{message + " at position " + std::to_string(position)},
      position_{position} {}

namespace {

// [snippet:parser-impl]
// A recursive-descent parser: one function per grammar line. It turns
// text into a tree; it does not evaluate anything.
// It reads the text left to right with one index, position_. Each
// parse_ function reads the longest piece of text its grammar line
// allows, starting at position_, leaves position_ just after it, and
// returns the tree for that piece. A function for a looser line calls the
// one for the next tighter line to read each of its parts. Any error
// throws ParseError at once. The `depth` parameter counts how many "not"s
// and "("s enclose the current point, to refuse very deep nesting.
//
// The helpers it uses (defined after this excerpt): skip_spaces() moves
// past spaces; read_word() reads the run of lowercase letters and _ at
// position_ (maybe empty); accept_word(word) and accept_char(ch) skip
// spaces, then consume that word or character and return true if it comes
// next, or otherwise leave the rest unread and return false.
class Parser {
public:
    // Keeps a view of the text and a reference to the known facts; it
    // copies neither, so both must outlive the parser. parse() below
    // uses it within one expression, so they do.
    Parser(std::string_view text, const Names& known) : text_{text}, known_{known} {}

    // Parse one whole rule, then insist that nothing but spaces is left:
    // "member staff" reads "member", stops at "staff", and is refused here.
    ExpressionPtr parse_all() {
        ExpressionPtr result = parse_rule(0);
        skip_spaces();
        if (position_ != text_.size()) {
            throw ParseError{"expected \"and\", \"or\", or the end", position_};
        }
        return result;
    }

private:
    // rule := and_rule { "or" and_rule }
    // Read one and_rule; then, for each "or" that follows, read the next
    // and_rule and join the two under a new Or node. The new node takes
    // ownership of the tree so far (std::move(left)) and becomes `left`,
    // so "a or b or c" builds Or(Or(a, b), c): grouped from the left.
    // std::move only marks `left` as movable; the move happens inside the
    // Or constructor, after parse_and has returned. If parse_and throws,
    // `left` still owns its tree and frees it as the exception passes.
    ExpressionPtr parse_rule(int depth) {
        ExpressionPtr left = parse_and(depth);
        while (accept_word("or")) {
            left = std::make_unique<Or>(std::move(left), parse_and(depth));
        }
        return left;
    }

    // and_rule := not_rule { "and" not_rule }, built the same way as above.
    // Because parse_rule calls this for each side of an "or", every "and"
    // is grouped before the "or"s around it.
    ExpressionPtr parse_and(int depth) {
        ExpressionPtr left = parse_not(depth);
        while (accept_word("and")) {
            left = std::make_unique<And>(std::move(left), parse_not(depth));
        }
        return left;
    }

    // not_rule := "not" not_rule | primary
    // After a "not", call this function again, one level deeper, for what
    // it negates; so "not not x" is Not(Not(x)). check_depth throws once
    // depth passes max_depth.
    ExpressionPtr parse_not(int depth) {
        check_depth(depth);
        if (accept_word("not")) {
            return std::make_unique<Not>(parse_not(depth + 1));
        }
        return parse_primary(depth);
    }

    // primary := fact | "(" rule ")"
    // Either a whole rule in brackets (start again from the loosest line,
    // one level deeper) or a single fact name.
    ExpressionPtr parse_primary(int depth) {
        skip_spaces();
        if (accept_char('(')) {
            ExpressionPtr inner = parse_rule(depth + 1);
            if (!accept_char(')')) {
                throw ParseError{"expected \")\"", position_};
            }
            return inner;  // the brackets leave no node: they only group
        }
        // Remember where the word starts, so an error can point at it.
        const std::size_t start = position_;
        const std::string_view word = read_word();
        // No word here (the end of the text, or a character such as ")", a
        // digit, or a capital letter), or a keyword where a fact should be,
        // as in "member and or staff".
        if (word.empty() || is_keyword(word)) {
            throw ParseError{"expected a fact or \"(\"", start};
        }
        // A misspelled or unknown fact is refused now, at load time.
        if (!known_.contains(word)) {
            throw ParseError{"unknown fact \"" + std::string{word} + "\"", start};
        }
        // std::string{word} copies the text out of the view: the Fact must
        // keep its own name, because the rule text may not outlive it.
        return std::make_unique<Fact>(std::string{word});
    }
    // [/snippet:parser-impl]

    void check_depth(int depth) const {
        if (depth > max_depth) {
            throw ParseError{"the rule is nested too deeply", position_};
        }
    }

    static bool is_keyword(std::string_view word) {
        return word == "and" || word == "or" || word == "not";
    }

    static bool is_word_char(char c) {
        return std::islower(static_cast<unsigned char>(c)) != 0 || c == '_';
    }

    void skip_spaces() {
        while (position_ < text_.size() &&
               std::isspace(static_cast<unsigned char>(text_[position_])) != 0) {
            ++position_;
        }
    }

    std::string_view read_word() {
        const std::size_t start = position_;
        while (position_ < text_.size() && is_word_char(text_[position_])) {
            ++position_;
        }
        return text_.substr(start, position_ - start);
    }

    // Consumes `word` if it comes next as a whole word.
    bool accept_word(std::string_view word) {
        skip_spaces();
        const std::size_t start = position_;
        if (read_word() == word) {
            return true;
        }
        position_ = start;
        return false;
    }

    bool accept_char(char c) {
        skip_spaces();
        if (position_ < text_.size() && text_[position_] == c) {
            ++position_;
            return true;
        }
        return false;
    }

    std::string_view text_;
    const Names& known_;
    std::size_t position_ = 0;
};

}  // namespace

ExpressionPtr parse(std::string_view text, const Names& known) {
    if (text.size() > max_length) {
        throw ParseError{"the rule is too long", max_length};
    }
    return Parser{text, known}.parse_all();
}

}  // namespace rules
