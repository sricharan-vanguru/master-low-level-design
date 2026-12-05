// Quotes three parcels with the final version, through its new interface.
#include "v5/pricing.hpp"

#include <chrono>
#include <cstdio>
#include <optional>

int main() {
    const v5::QuoteTerms weekday_terms{std::chrono::Tuesday, 12.5, false};
    const v5::QuoteTerms member_saturday{std::chrono::Saturday, 12.5, true};

    struct Example {
        const char* label;
        v5::Parcel parcel;
        const v5::QuoteTerms& terms;
    };
    const Example examples[] = {
        {"2.5 kg to zone 1, standard, Tuesday", {1, 2.5, v5::Service::standard, false}, weekday_terms},
        {"7.5 kg to zone 2, express, fragile, member, Saturday", {2, 7.5, v5::Service::express, true}, member_saturday},
        {"1 kg to zone 4, overnight, Tuesday", {4, 1.0, v5::Service::overnight, false}, weekday_terms},
    };
    for (const Example& example : examples) {
        const std::optional<double> price = v5::quote(example.parcel, example.terms);
        if (price) {
            std::printf("%s: $%.2f\n", example.label, *price);
        } else {
            std::printf("%s: cannot be sent\n", example.label);
        }
    }
}
