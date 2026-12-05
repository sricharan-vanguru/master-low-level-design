// CPP-06 exercise answer: a scope guard for a "maintenance mode" flag.
//
// Ownership: MaintenanceWindow does not own the Catalog; the Catalog must
// outlive it. It owns only the responsibility of ending maintenance.
// Thread safety: none.
#pragma once

namespace lld::raii {

// [snippet:catalog]
// A catalog that can be switched into "maintenance mode" and back. The
// flag is the resource here: whoever switches it on must switch it off.
class Catalog {
public:
    void begin_maintenance() noexcept { in_maintenance_ = true; }
    void end_maintenance() noexcept { in_maintenance_ = false; }
    [[nodiscard]] bool in_maintenance() const noexcept { return in_maintenance_; }

private:
    bool in_maintenance_ = false;
};
// [/snippet:catalog]

// [snippet:window]
// Begins maintenance when constructed and ends it when destroyed, so no
// early return or exception can leave the catalog stuck in maintenance.
// A guard like this is called a scope guard. Give it a name when you
// create it, so that it lives until the end of the block.
class MaintenanceWindow {
public:
    // Takes the catalog by reference (it cannot be null) and keeps its
    // address, &catalog, in a pointer. `->` calls a member through a pointer.
    explicit MaintenanceWindow(Catalog& catalog) : catalog_(&catalog) {
        catalog_->begin_maintenance();
    }
    ~MaintenanceWindow() { catalog_->end_maintenance(); }

    // Not copyable: a copy would end maintenance a second time, and the
    // first copy to be destroyed would end it while the other still ran.
    MaintenanceWindow(const MaintenanceWindow&) = delete;
    MaintenanceWindow& operator=(const MaintenanceWindow&) = delete;

private:
    Catalog* catalog_;  // non-owning, never null
};
// [/snippet:window]

}  // namespace lld::raii
