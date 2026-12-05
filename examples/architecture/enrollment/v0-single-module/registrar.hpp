#pragma once

#include <deque>
#include <map>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

// [snippet:registrar]
// Version 0 of the enrollment program: one class does everything. It
// reads a command, applies the rules, keeps the data, and writes the
// notifications. The idea to notice is that every job lives behind one
// public function, run(): there is no way to ask for "the waitlist rule"
// without also going through the text parsing and the reply wording.
// It never throws for a bad command; every problem becomes a "refused:"
// reply string.
class Registrar {
public:
    // Notifications are written to `notifications`, which must outlive
    // the Registrar. The class keeps only a reference (see notifications_
    // below), so it borrows the stream and never owns or closes it.
    // `explicit` stops a stream from turning into a Registrar by accident.
    explicit Registrar(std::ostream& notifications);

    // Runs one command line and returns the reply, "ok: ..." or "refused: ...".
    // std::string_view is a cheap, read-only view of someone else's text, so
    // the caller's line is not copied just to be read. Any notification for
    // this command is written to the stream before the reply is returned.
    std::string run(std::string_view line);

private:
    // One course and everything known about it, kept together by value.
    // The two lists hold student ids (strings), not Student objects: a
    // student's name is looked up in students_ when a report needs it.
    struct Course {
        std::string title;
        int capacity = 1;
        std::vector<std::string> seated;   // student ids, in enrollment order
        std::deque<std::string> waitlist;  // student ids, first in line first
    };
    // A std::deque is used for the waitlist because the first student leaves
    // from the front (pop_front) when a seat opens and new students join at
    // the back (push_back), and a deque does both cheaply. A std::vector
    // suits `seated`, where new students are only ever added at the end.

    // One handler per command word. Each takes the whole command split into
    // words (words[0] is the command itself, words[1] the first argument)
    // and returns the reply text. report is `const` because it only reads.
    std::string add_course(const std::vector<std::string>& words);
    std::string add_student(const std::vector<std::string>& words);
    std::string enroll(const std::vector<std::string>& words);
    std::string drop(const std::vector<std::string>& words);
    std::string report(const std::vector<std::string>& words) const;

    // The data lives in plain maps owned by the Registrar. A std::map keeps
    // its keys sorted and finds a key quickly, even when there are many.
    std::map<std::string, Course> courses_;        // by course code
    std::map<std::string, std::string> students_;  // student id -> name
    // A reference member: the stream belongs to whoever built the Registrar
    // (main passes std::cout, the tests pass a string stream).
    std::ostream& notifications_;
};
// [/snippet:registrar]
