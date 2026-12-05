#pragma once

// FLAWED EXAMPLE (PRC-06, snippet 8): an exercise. Compiled to show that it
// builds without warnings; never run as a test. The problem is named on the
// page, in the hidden answer. Reworked in practice/smells/fixed/reading_format.hpp.

#include <iomanip>
#include <memory>
#include <sstream>
#include <string>

namespace prc_smell_flawed {

// [snippet:flawed]
// FLAWED (exercise: find the problem; do not copy).
// Formats a room sensor's temperature for a small wall display. The display
// shows Celsius, and that is the only format anyone has asked for.
class IReadingFormatter {
public:
    virtual ~IReadingFormatter() = default;
    [[nodiscard]] virtual std::string format(double value) const = 0;
};

// Unit supplies a suffix; Precision is digits after the point; ShowSign adds
// a plus sign to values above zero.
template <typename Unit, int Precision = 1, bool ShowSign = false>
class ReadingFormatter final : public IReadingFormatter {
public:
    [[nodiscard]] std::string format(double value) const override {
        std::ostringstream out;
        out << std::fixed << std::setprecision(Precision);  // always that many digits
        if (ShowSign && value > 0) {
            out << '+';
        }
        out << value << Unit::suffix;
        return out.str();
    }
};

struct Celsius {
    static constexpr const char* suffix = " C";
};

enum class FormatterKind { standard };

class FormatterFactory {
public:
    static std::unique_ptr<IReadingFormatter> create(FormatterKind kind) {
        switch (kind) {
            case FormatterKind::standard:
                return std::make_unique<ReadingFormatter<Celsius>>();
        }
        return nullptr;  // not reached while the enum has one value
    }
};

// The one caller.
inline std::string display_text(double celsius) {
    return FormatterFactory::create(FormatterKind::standard)->format(celsius);
}
// [/snippet:flawed]

}  // namespace prc_smell_flawed
