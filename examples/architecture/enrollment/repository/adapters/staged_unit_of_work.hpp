#pragma once

#include <functional>
#include <optional>
#include <utility>

#include "repositories.hpp"
#include "tables.hpp"

namespace adapters {

// [snippet:staged]
// The unit of work both storage adapters share. Reads see the committed
// tables with this unit's own changes on top. Commit hands the changes
// to the storage's keep function, which must keep all of them or throw.
// `final` means no class may derive from this one.
class StagedUnitOfWork final : public store::UnitOfWork {
public:
    // The type of the storage's keep function: anything that can be called
    // with the pending changes and returns nothing. std::function can hold
    // a lambda, so each storage passes a short lambda instead of a class.
    using Keep = std::function<void(const Tables& changes)>;

    // `committed` is the storage's data and must outlive this object.
    // Stores the address of the storage's tables (no copy is made) and
    // takes over the keep function with std::move.
    StagedUnitOfWork(const Tables& committed, Keep keep)
        : committed_{&committed}, keep_{std::move(keep)} {}
    // The repositories point back at this object, so it stays where it is.
    StagedUnitOfWork(const StagedUnitOfWork&) = delete;
    StagedUnitOfWork& operator=(const StagedUnitOfWork&) = delete;
    // (Declaring the copy operations deleted also means the compiler makes
    // no move operations, so the object cannot be moved either.)

    // `override` asks the compiler to check that these really replace the
    // interface's virtual functions. Each returns one of the members below.
    store::CourseRepository& courses() override { return courses_; }
    store::LoadRepository& loads() override { return loads_; }
    void commit() override;

private:
    // The two repositories are nested classes, so they may use the unit of
    // work's private members (changes_ and committed_) through owner_.
    // They hold no data of their own.
    class Courses final : public store::CourseRepository {
    public:
        explicit Courses(StagedUnitOfWork& owner) : owner_{&owner} {}
        std::optional<domain::Course> find(const domain::CourseCode& code) const override;
        void add(const domain::Course& course) override;

    private:
        StagedUnitOfWork* owner_;  // the unit of work that contains this object
    };

    class Loads final : public store::LoadRepository {
    public:
        explicit Loads(StagedUnitOfWork& owner) : owner_{&owner} {}
        std::optional<domain::StudentLoad> find(const domain::StudentId& student) const override;
        void add(const domain::StudentLoad& load) override;

    private:
        StagedUnitOfWork* owner_;
    };

    // Members are built top to bottom, so courses_ and loads_ come last.
    // While being built they only store `this` (the address of the object
    // being built); they use it later, in a find or add, when all exist.
    const Tables* committed_;  // non-owning, never null
    Tables changes_;           // added since the start or the last commit
    Keep keep_;
    Courses courses_{*this};
    Loads loads_{*this};
};
// [/snippet:staged]

}  // namespace adapters
