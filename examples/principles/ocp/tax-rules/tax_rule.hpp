#pragma once

#include "line.hpp"

// [snippet:rule]
// How one region taxes one line. New regions whose rules differ in
// *behaviour* add a new class; they do not edit this one or the others.
// It is an interface: `= 0` (pure virtual) means TaxRule has no answer of
// its own, and every concrete rule must supply one with `override`.
// Callers hold a `const TaxRule&` and call tax_cents; the version that
// runs is the real rule's.
class TaxRule {
public:
    // Virtual, so destroying a rule through a TaxRule pointer (as the
    // calculator's unique_ptr does) runs the concrete rule's destructor.
    virtual ~TaxRule() = default;
    // The tax in cents on one line. `const`: asking never changes the
    // rule. A rule may throw for a bad line (they all call amount_cents).
    virtual long long tax_cents(const Line& line) const = 0;

protected:
    // Protected: only derived classes construct or copy the TaxRule part,
    // so nobody can copy "just the TaxRule part" of a concrete rule.
    TaxRule() = default;
    TaxRule(const TaxRule&) = default;
    TaxRule& operator=(const TaxRule&) = default;
};
// [/snippet:rule]
