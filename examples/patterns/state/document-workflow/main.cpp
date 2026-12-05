#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

#include "before.hpp"
#include "document.hpp"
#include "scenario.hpp"
#include "variant_form.hpp"

int main() {
    // [snippet:usage]
    // Run the same story three times, once per design, by naming the type
    // in the angle brackets. Print the state-object version in full.
    const std::vector<std::string> with_objects = review_story<Document>();
    for (const std::string& line : with_objects) {
        std::cout << line << '\n';
    }

    // == on two vectors is true only if they have the same length and every
    // line matches.
    const std::vector<std::string> with_variant = review_story<var::Document>();
    std::cout << "variant form agrees: " << (with_variant == with_objects ? "yes" : "no") << '\n';

    const std::vector<std::string> with_switch = review_story<before::Document>();
    std::cout << "enum + switch version differs:\n";
    // Print only the lines where the enum + switch log differs. The loop
    // stops at the end of the shorter log, so neither is read past its end;
    // i + 1 turns the 0-based index into a step number counted from 1.
    for (std::size_t i = 0; i < with_objects.size() && i < with_switch.size(); ++i) {
        if (with_switch[i] != with_objects[i]) {
            std::cout << "  step " << i + 1 << ": " << with_switch[i] << '\n';
        }
    }
    // [/snippet:usage]
}
