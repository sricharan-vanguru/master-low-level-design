#include "handler.hpp"

#include <variant>
#include <vector>

#include "requests.hpp"

namespace app {

namespace {

// [snippet:route]
// The boundary checks the request; only a checked command reaches the
// service.
// run takes the boundary's answer (a command, or a list of problems) and
// `use`, the function to call with the command. Command and Use are
// template parameters: the compiler works them out from the arguments,
// so one run serves both CreateCourse and Enroll.
template <typename Command, typename Use>
api::Reply run(const boundary::Checked<Command>& checked, Use use) {
    // std::get_if gives a pointer to the list of problems if that is what
    // the variant holds, and nullptr if it holds the command. Declaring
    // `problems` inside the if means it exists only where it is non-null.
    if (const auto* problems = std::get_if<std::vector<api::FieldProblem>>(&checked)) {
        return api::invalid_request(*problems);  // 400, every problem; the service is not called
    }
    // Not problems, so it must be the command. std::get reads it; it
    // would throw std::bad_variant_access for the wrong type, which the
    // check above rules out.
    return use(std::get<Command>(checked));
}

// Picks the request type from how the text starts, hands the rest to
// the matching boundary check, and, if that passes, to the service.
// Any other text, such as "DELETE /courses/CS101", is not_found("route").
api::Reply route(EnrollmentService& service, std::string_view request) {
    constexpr std::string_view create = "POST /courses ";
    constexpr std::string_view enroll = "POST /enroll ";
    // substr(0, count) is the first count characters (or all of a shorter text),
    // so this asks "does the request start with create?".
    if (request.substr(0, create.size()) == create) {
        // The query after the prefix goes to the boundary first. The
        // lambda is the `use` step: [&] captures `service` by reference,
        // so the lambda calls the real service, not a copy of it.
        return run(boundary::check_create_course(request.substr(create.size())),
                   [&](const boundary::CreateCourse& command) {
                       return service.create_course(command);
                   });
    }
    if (request.substr(0, enroll.size()) == enroll) {
        return run(boundary::check_enroll(request.substr(enroll.size())),
                   [&](const boundary::Enroll& command) { return service.enroll(command); });
    }
    return api::not_found("route");
}
// [/snippet:route]

}  // namespace

std::string handle(EnrollmentService& service, std::string_view request, std::ostream& log) {
    return answer([&] { return route(service, request); }, log);
}

}  // namespace app
