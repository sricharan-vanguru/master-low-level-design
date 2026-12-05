// PRC-08 task 3, reference solution. The same Playlist, with the same
// behaviour for every call the characterization tests (start/tests) make,
// but each Track is owned by a std::unique_ptr, so no line deletes anything
// by hand. Two things changed on purpose, both only where the start code was
// broken:
// - add() can no longer leak: the checks run before anything is allocated,
//   and the new Track is owned by a unique_ptr from the moment it exists.
// - Copying a Playlist no longer compiles (it was a double delete), and
//   moving one now really moves the tracks. The copy is deleted by hand; see
//   the comment above the special member functions for why.
#pragma once

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace prc_refactor_playlist {

struct Track {
    std::string title;
    int seconds = 0;
};

// An ordered list of tracks with unique titles. find() hands out pointers to
// tracks; a pointer stays valid until that track is removed or the playlist
// is cleared or destroyed, however many other tracks are added. Each Track
// lives in its own heap allocation for that reason: when the vector grows, it
// moves the unique_ptrs, not the Tracks they point to.
class Playlist {
public:
    // [snippet:special]
    // The destructor, and the moves, are the ones the compiler writes: they
    // destroy or move the vector, and each unique_ptr deletes or hands over its
    // Track. Copying is deleted by hand. A copy would not compile anyway, but
    // only when someone tries it, with a long error from inside std::vector;
    // and std::is_copy_constructible_v would still say true, because vector
    // does not tell the type traits that its elements cannot be copied.
    Playlist() = default;
    Playlist(const Playlist&) = delete;
    Playlist& operator=(const Playlist&) = delete;
    Playlist(Playlist&&) noexcept = default;
    Playlist& operator=(Playlist&&) noexcept = default;
    ~Playlist() = default;
    // [/snippet:special]

    // [snippet:add]
    // Adds a track at the end and returns a pointer to it. Throws
    // std::invalid_argument for an empty title, a length below 1 second, or
    // a title already in the list; the playlist is then unchanged (the strong
    // exception guarantee, now also when push_back throws).
    const Track* add(const std::string& title, int seconds) {
        if (title.empty() || seconds < 1) {
            throw std::invalid_argument("a track needs a title and a length");
        }
        if (find(title) != nullptr) {
            throw std::invalid_argument("already in the playlist: " + title);
        }
        auto track = std::make_unique<Track>(Track{title, seconds});
        const Track* result = track.get();  // non-owning; the playlist owns it
        // If push_back throws, `track` still owns the Track and frees it.
        tracks_.push_back(std::move(track));
        return result;
    }
    // [/snippet:add]

    // Removes the track with this title. Returns false if there is none.
    // erase destroys the unique_ptr, which deletes the Track.
    bool remove(const std::string& title) {
        for (auto it = tracks_.begin(); it != tracks_.end(); ++it) {
            if ((*it)->title == title) {
                tracks_.erase(it);
                return true;
            }
        }
        return false;
    }

    void clear() { tracks_.clear(); }  // each unique_ptr deletes its Track

    // The track with this title, or nullptr. The playlist keeps ownership.
    const Track* find(const std::string& title) const {
        for (const auto& track : tracks_) {
            if (track->title == title) {
                return track.get();
            }
        }
        return nullptr;
    }

    std::size_t size() const { return tracks_.size(); }

    int total_seconds() const {
        int total = 0;
        for (const auto& track : tracks_) {
            total += track->seconds;
        }
        return total;
    }

    std::vector<std::string> titles() const {
        std::vector<std::string> result;
        for (const auto& track : tracks_) {
            result.push_back(track->title);
        }
        return result;
    }

private:
    // [snippet:member]
    // Owns every Track. Moving the vector moves the pointers, not the Tracks,
    // so pointers from find() stay valid across a move of the Playlist.
    std::vector<std::unique_ptr<Track>> tracks_;
    // [/snippet:member]
};

}  // namespace prc_refactor_playlist
