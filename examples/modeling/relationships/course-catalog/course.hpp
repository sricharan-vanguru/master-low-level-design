// MOD-04 example: each relationship kind between classes, and how it is
// written in C++.
//
// Ownership: a Course owns its sessions and assessments (composition). It
// refers to its lead Instructor without owning it (association): the
// Instructor must outlive the Course. Thread safety: none.
#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace lld::relationships {

// [snippet:instructor]
// Exists independently of any course: hired before, and may outlive, them.
class Instructor {
public:
    explicit Instructor(std::string name) : name_(std::move(name)) {}
    [[nodiscard]] const std::string& name() const noexcept { return name_; }

private:
    std::string name_;
};
// [/snippet:instructor]

// [snippet:session]
// A value that is part of one course: a weekly time slot, such as "Mon at
// 9 in room B12". It is a plain struct: three public fields and no rules,
// because any weekday, hour, and room make a sensible slot here. A course
// keeps its sessions by value, so each Session lives inside its course and
// is destroyed with it. Callers build one with braces, in field order:
// Session{"Mon", 9, "B12"}.
struct Session {
    std::string weekday;  // a short day name, such as "Mon"
    int start_hour = 9;   // 24-hour clock; 9 if a caller leaves it out
    std::string room;
};
// [/snippet:session]

// [snippet:assessment]
// Inheritance: an exam and a project are both assessments. They differ in
// what they store and how they describe themselves; the course treats them
// alike.
//
// Assessment is an interface (an abstract base class): it says what every
// assessment can do, and leaves how to the derived classes. `= 0` after a
// virtual function makes it "pure": Assessment has no body for it, so no
// plain Assessment object can be created, only an Exam or a Project.
class Assessment {
public:
    // Virtual, so that destroying an Exam through a pointer to Assessment
    // (as the course's unique_ptrs do) runs Exam's destructor too.
    virtual ~Assessment() = default;
    // How much this assessment counts towards the final mark, in percent.
    [[nodiscard]] virtual int weight_percent() const = 0;
    // One line of text for a person to read, such as "exam (60 minutes, 70%)".
    [[nodiscard]] virtual std::string describe() const = 0;

protected:
    // Protected, not public: only derived classes may construct, copy, or
    // assign the Assessment part. Outside code therefore cannot copy an
    // Exam through an Assessment&, which would copy only the base part
    // (object slicing).
    Assessment() = default;
    Assessment(const Assessment&) = default;
    Assessment& operator=(const Assessment&) = default;
};

// An exam: how long it lasts and how much it counts. `final` means no class
// may derive from Exam. `override` (below) asks the compiler to check that
// each function really replaces a virtual function of Assessment.
class Exam final : public Assessment {
public:
    // Stores both numbers as given; this example does not check them.
    Exam(int minutes, int weight_percent) : minutes_(minutes), weight_(weight_percent) {}
    [[nodiscard]] int weight_percent() const override { return weight_; }
    [[nodiscard]] std::string describe() const override;

private:
    int minutes_;
    int weight_;
};

// A project: the week it is due and how much it counts. Same shape as Exam,
// different data, and a different describe().
class Project final : public Assessment {
public:
    Project(int due_week, int weight_percent) : due_week_(due_week), weight_(weight_percent) {}
    [[nodiscard]] int weight_percent() const override { return weight_; }
    [[nodiscard]] std::string describe() const override;

private:
    int due_week_;
    int weight_;
};
// [/snippet:assessment]

// [snippet:course]
// One course, such as CS101. It shows three relationships at once:
//   - composition: it owns its sessions (by value) and its assessments
//     (through unique_ptr), and destroys them when it is destroyed;
//   - association: it refers to its lead Instructor through a pointer it
//     does not own, so the Instructor must outlive the Course;
//   - it can be moved but not copied, because two courses must not own the
//     same assessments.
// add_assessment throws std::invalid_argument for a null pointer.
class Course {
public:
    // Association: the course refers to its lead, who must outlive it.
    // code and title are taken by value and moved into the members (one
    // copy at most, made by the caller). `lead_(&lead)` stores the address
    // of the instructor: a reference cannot be null, so the pointer is not.
    Course(std::string code, std::string title, const Instructor& lead)
        : code_(std::move(code)), title_(std::move(title)), lead_(&lead) {}

    // Composition through unique_ptr: two courses must never own the same
    // assessments, so copying is deleted; moving hands everything over.
    // (Deleted explicitly: std::vector<std::unique_ptr<T>> claims to be
    // copyable to type traits, and only fails when the copy is compiled.)
    Course(const Course&) = delete;
    Course& operator=(const Course&) = delete;
    // `= default` asks the compiler to write the usual move: each member is
    // moved, so the vectors (and the unique_ptrs in them) change hands
    // without copying. noexcept promises the move cannot throw.
    Course(Course&&) noexcept = default;
    Course& operator=(Course&&) noexcept = default;
    ~Course() = default;

    [[nodiscard]] const std::string& code() const noexcept { return code_; }
    [[nodiscard]] const std::string& title() const noexcept { return title_; }
    // `*lead_` follows the pointer back to the Instructor object itself.
    [[nodiscard]] const Instructor& lead() const noexcept { return *lead_; }
    // Points the course at a different instructor. Neither instructor is
    // created, copied, or destroyed: only the stored address changes.
    void change_lead(const Instructor& lead) noexcept { lead_ = &lead; }

    // Composition: sessions and assessments are created for this course,
    // stored inside it, and destroyed with it.
    // The Session is taken by value (the caller's braces build it right
    // here) and then moved into the vector, so no second copy is made.
    void add_session(Session session) { sessions_.push_back(std::move(session)); }
    // Takes ownership of one assessment. The caller passes a unique_ptr
    // (usually from std::make_unique), so after the call the course is its
    // only owner. Throws std::invalid_argument if the pointer is null.
    void add_assessment(std::unique_ptr<Assessment> assessment);

    [[nodiscard]] const std::vector<Session>& sessions() const noexcept { return sessions_; }
    // The weights of all assessments added together (0 if there are none).
    [[nodiscard]] int total_weight_percent() const;
    // One describe() line per assessment, in the order they were added.
    [[nodiscard]] std::vector<std::string> assessment_descriptions() const;

private:
    std::string code_;
    std::string title_;
    const Instructor* lead_;  // never null; not owned
    std::vector<Session> sessions_;  // stored by value: owned, no pointers
    // Each element is a unique_ptr to a base class, so one vector can hold
    // Exams and Projects side by side. When the course is destroyed, the
    // vector destroys each unique_ptr, which deletes its assessment.
    std::vector<std::unique_ptr<Assessment>> assessments_;
};
// [/snippet:course]

}  // namespace lld::relationships
