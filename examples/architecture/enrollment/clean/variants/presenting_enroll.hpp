#pragma once

#include <string>

#include "input_boundaries.hpp"

// The classic clean-architecture flow, for comparison: the use case does
// not return its response; it pushes it to an output boundary, which a
// presenter implements. Only the tests use this file.
namespace variants {

// [snippet:output-boundary]
// The output boundary: an interface the use case calls to hand over its
// result. A presenter implements it. present returns void, so the result
// travels by this call ("push") instead of as a return value.
class EnrollStudentOutput {
public:
    virtual ~EnrollStudentOutput() = default;
    // `= 0`: every presenter must say what it does with a response.
    virtual void present(const use_cases::EnrollResponse& response) = 0;

protected:
    EnrollStudentOutput() = default;
    EnrollStudentOutput(const EnrollStudentOutput&) = default;
    EnrollStudentOutput& operator=(const EnrollStudentOutput&) = default;
};

// The push form of the enroll use case. It reuses the returning
// interactor, so the rules are written once.
class PresentingEnrollStudent {
public:
    // Both must outlive this object.
    PresentingEnrollStudent(use_cases::EnrollStudentInput& use_case, EnrollStudentOutput& output)
        : use_case_{&use_case}, output_{&output} {}

    // Returns nothing: the response goes to the output boundary instead.
    // Read it inside out: use_case_->execute(request) runs the real enroll
    // interactor and returns its EnrollResponse, and that response is
    // passed straight to output_->present. So exactly one present call
    // happens per execute, unless execute throws.
    void execute(const use_cases::EnrollRequest& request) {
        output_->present(use_case_->execute(request));
    }

private:
    use_cases::EnrollStudentInput* use_case_;  // non-owning, never null
    EnrollStudentOutput* output_;              // non-owning, never null
};

// A presenter object: it keeps the view model until the view reads it.
class ConsoleEnrollPresenter final : public EnrollStudentOutput {
public:
    // Words the response with the console's existing console::present
    // and stores the text in view_model_, replacing the previous one.
    void present(const use_cases::EnrollResponse& response) override;
    // A reference to the stored text. Read it before the next present
    // call: that call overwrites the string.
    const std::string& view_model() const { return view_model_; }

private:
    std::string view_model_;  // the last reply; empty until the first present
};
// [/snippet:output-boundary]

}  // namespace variants
