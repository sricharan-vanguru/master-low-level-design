#include "presenting_enroll.hpp"

#include "console_presenter.hpp"

namespace variants {

void ConsoleEnrollPresenter::present(const use_cases::EnrollResponse& response) {
    view_model_ = console::present(response);
}

}  // namespace variants
