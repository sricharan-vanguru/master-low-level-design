// PRC-08 task 3, start code. It works for the calls its characterization
// tests make, and they pass, but it owns its tracks through raw pointers and
// frees them by hand in four places. Two things are wrong with that:
// - If push_back in add() throws (it can, with std::bad_alloc), the new
//   Track is leaked: nothing deletes it.
// - Copying or moving a Playlist compiles and copies the pointers, so two
//   playlists delete the same tracks: a double delete, which is undefined
//   behaviour. Nothing stops a caller from writing `Playlist b = a;`.
#pragma once

#include <cstddef>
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
// is cleared or destroyed, however many other tracks are added.
class Playlist {
public:
    Playlist() = default;
    ~Playlist() {
        for (Track* track : tracks_) {
            delete track;  // manual cleanup, place 1
        }
    }

    // Adds a track at the end and returns a pointer to it. Throws
    // std::invalid_argument for an empty title, a length below 1 second, or
    // a title already in the list; the playlist is then unchanged.
    const Track* add(const std::string& title, int seconds) {
        Track* track = new Track{title, seconds};
        if (title.empty() || seconds < 1) {
            delete track;  // manual cleanup, place 2
            throw std::invalid_argument("a track needs a title and a length");
        }
        for (const Track* existing : tracks_) {
            if (existing->title == title) {
                delete track;  // manual cleanup, place 2 again
                throw std::invalid_argument("already in the playlist: " + title);
            }
        }
        tracks_.push_back(track);  // if this throws, track is leaked
        return track;
    }

    // Removes the track with this title. Returns false if there is none.
    bool remove(const std::string& title) {
        for (auto it = tracks_.begin(); it != tracks_.end(); ++it) {
            if ((*it)->title == title) {
                delete *it;  // manual cleanup, place 3
                tracks_.erase(it);
                return true;
            }
        }
        return false;
    }

    void clear() {
        for (Track* track : tracks_) {
            delete track;  // manual cleanup, place 4
        }
        tracks_.clear();
    }

    // The track with this title, or nullptr. The playlist keeps ownership.
    const Track* find(const std::string& title) const {
        for (const Track* track : tracks_) {
            if (track->title == title) {
                return track;
            }
        }
        return nullptr;
    }

    std::size_t size() const { return tracks_.size(); }

    int total_seconds() const {
        int total = 0;
        for (const Track* track : tracks_) {
            total += track->seconds;
        }
        return total;
    }

    std::vector<std::string> titles() const {
        std::vector<std::string> result;
        for (const Track* track : tracks_) {
            result.push_back(track->title);
        }
        return result;
    }

private:
    std::vector<Track*> tracks_;  // owns every Track it points to
};

}  // namespace prc_refactor_playlist
