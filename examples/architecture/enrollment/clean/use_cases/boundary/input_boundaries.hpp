#pragma once

#include "models.hpp"

// Input boundaries: one interface per use case. A controller depends on
// these and on the models, and on nothing else in the use-cases ring.
namespace use_cases {

// [snippet:enroll-input]
// The input boundary of the enroll use case: an interface with one job,
// "run enroll for this request and give me the response". The console's
// controller calls it; the EnrollStudent interactor implements it. The
// controller therefore depends on this small header and the models, never
// on the interactor, the gateways, or the entities.
class EnrollStudentInput {
public:
    // Virtual, so destroying an interactor through a pointer or reference
    // to this interface runs the right destructor.
    virtual ~EnrollStudentInput() = default;
    // `= 0` makes this a pure virtual function: the interface has no body
    // for it, and each implementation must supply one.
    virtual EnrollResponse execute(const EnrollRequest& request) = 0;

    // Protected special members: only derived classes can construct, copy,
    // or assign the interface part. Outside code cannot assign one object
    // to another through EnrollStudentInput references, which would copy
    // only the interface part (slicing). The idiom reference's section on
    // interfaces explains this pattern.
protected:
    EnrollStudentInput() = default;
    EnrollStudentInput(const EnrollStudentInput&) = default;
    EnrollStudentInput& operator=(const EnrollStudentInput&) = default;
};
// [/snippet:enroll-input]

class AddCourseInput {
public:
    virtual ~AddCourseInput() = default;
    virtual AddCourseResponse execute(const AddCourseRequest& request) = 0;

protected:
    AddCourseInput() = default;
    AddCourseInput(const AddCourseInput&) = default;
    AddCourseInput& operator=(const AddCourseInput&) = default;
};

class AddStudentInput {
public:
    virtual ~AddStudentInput() = default;
    virtual AddStudentResponse execute(const AddStudentRequest& request) = 0;

protected:
    AddStudentInput() = default;
    AddStudentInput(const AddStudentInput&) = default;
    AddStudentInput& operator=(const AddStudentInput&) = default;
};

class DropStudentInput {
public:
    virtual ~DropStudentInput() = default;
    virtual DropResponse execute(const DropRequest& request) = 0;

protected:
    DropStudentInput() = default;
    DropStudentInput(const DropStudentInput&) = default;
    DropStudentInput& operator=(const DropStudentInput&) = default;
};

// Reporting changes nothing, so its execute is const.
class ReportCourseInput {
public:
    virtual ~ReportCourseInput() = default;
    virtual ReportResponse execute(const ReportRequest& request) const = 0;

protected:
    ReportCourseInput() = default;
    ReportCourseInput(const ReportCourseInput&) = default;
    ReportCourseInput& operator=(const ReportCourseInput&) = default;
};

}  // namespace use_cases
