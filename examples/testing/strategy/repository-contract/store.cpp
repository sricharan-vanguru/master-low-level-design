#include "store.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <utility>

namespace lockers {

void MemoryStore::add(const Reservation& reservation) {
    const bool has_space = std::any_of(reservation.code.begin(), reservation.code.end(),
                                       [](unsigned char c) { return std::isspace(c) != 0; });
    if (reservation.code.empty() || has_space) {
        throw std::invalid_argument("a code must be non-empty, with no whitespace");
    }
    if (by_code_.contains(reservation.code)) {
        throw AlreadyReserved("code " + reservation.code + " is already reserved");
    }
    for (const auto& [code, existing] : by_code_) {
        if (existing.compartment == reservation.compartment) {
            throw AlreadyReserved("compartment " + std::to_string(reservation.compartment) +
                                  " is already reserved");
        }
    }
    by_code_.emplace(reservation.code, reservation);
}

std::optional<Reservation> MemoryStore::find(std::string_view code) const {
    const auto found = by_code_.find(code);
    if (found == by_code_.end()) return std::nullopt;
    return found->second;
}

bool MemoryStore::remove(std::string_view code) {
    const auto found = by_code_.find(code);
    if (found == by_code_.end()) return false;
    by_code_.erase(found);
    return true;
}

std::vector<Reservation> MemoryStore::all() const {
    std::vector<Reservation> out;
    out.reserve(by_code_.size());
    for (const auto& [code, r] : by_code_) out.push_back(r);
    std::sort(out.begin(), out.end(),
              [](const Reservation& a, const Reservation& b) { return a.compartment < b.compartment; });
    return out;
}

namespace {

// [snippet:file-format]
// One line per reservation: code, compartment, deadline in minutes.
Reservation parse_line(const std::string& line, const std::filesystem::path& path) {
    std::istringstream in(line);
    Reservation r;
    long long expires = 0;
    if (!(in >> r.code >> r.compartment >> expires) || !(in >> std::ws).eof()) {
        throw std::runtime_error("malformed line in " + path.string() + ": " + line);
    }
    r.expires = Minutes(expires);
    return r;
}

MemoryStore load(const std::filesystem::path& path) {
    MemoryStore store;
    std::ifstream in(path);
    if (!in) {
        if (!std::filesystem::exists(path)) return store;  // a new locker: no file yet
        throw std::runtime_error("cannot read " + path.string());
    }
    std::string line;
    while (std::getline(in, line)) store.add(parse_line(line, path));
    if (in.bad()) throw std::runtime_error("cannot read " + path.string());
    return store;
}

void save(const std::filesystem::path& path, const MemoryStore& store) {
    std::filesystem::path temporary = path;
    temporary += ".tmp";
    {
        std::ofstream out(temporary, std::ios::trunc);
        for (const Reservation& r : store.all()) {
            out << r.code << ' ' << r.compartment << ' ' << r.expires.count() << '\n';
        }
        out.close();
        if (!out) throw std::runtime_error("cannot write " + temporary.string());
    }
    // Replaces the old file in one step. Not durable across a power cut:
    // see the comment on FileStore.
    std::filesystem::rename(temporary, path);
}
// [/snippet:file-format]

}  // namespace

// [snippet:file-store-impl]
// The parameter is moved into path_, and then path_ (not the moved-from
// parameter) is passed to load(), which reads the file into a MemoryStore.
// This order is safe because path_ is declared, and so set, before cache_.
FileStore::FileStore(std::filesystem::path path) : path_(std::move(path)), cache_(load(path_)) {}

// Each change is made to a copy, saved, and only then kept, so a failed
// save leaves both the file and this object as they were.
// Step by step: copy the current contents; add to the copy (which may
// throw AlreadyReserved or std::invalid_argument); save the copy, through
// a temporary file (which may throw); only if both worked, move the
// copy into cache_. A throw at any step skips the steps after it.
void FileStore::add(const Reservation& reservation) {
    MemoryStore next = cache_;  // a full copy of every reservation
    next.add(reservation);
    save(path_, next);
    cache_ = std::move(next);  // keep the new contents; `next` is not used again
}

// Reading never touches the file: the copy in memory is up to date.
std::optional<Reservation> FileStore::find(std::string_view code) const { return cache_.find(code); }

// The same copy, change, save, keep steps as add().
bool FileStore::remove(std::string_view code) {
    MemoryStore next = cache_;
    if (!next.remove(code)) return false;  // no such code: nothing to save
    save(path_, next);
    cache_ = std::move(next);
    return true;
}

std::vector<Reservation> FileStore::all() const { return cache_.all(); }
// [/snippet:file-store-impl]

}  // namespace lockers
