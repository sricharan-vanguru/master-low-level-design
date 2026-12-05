#pragma once

#include <istream>
#include <ostream>

#include "tables.hpp"

namespace adapters {

// [snippet:format]
// The text format of the file store, one record per line:
//   course CS101 2 Software Design
//   seated S1 S2
//   waiting S3
//   load S3 CS101 MA101
// A course's seated and waiting lines follow its course line, in order.
// The words are separated by single spaces; the title is everything after
// the capacity. An empty list is written as the label alone ("waiting").
// write_tables writes every course (with its two lines), then every load.
// It does not report errors itself: the caller checks the stream.
void write_tables(std::ostream& out, const Tables& tables);

// Rebuilds the aggregates through their roots, so a file that breaks a
// rule is refused. Throws std::runtime_error naming the bad line, such as
// "line 2: breaks the course's rules"; on a throw, nothing read so far is
// returned. Blank lines are skipped.
Tables read_tables(std::istream& in);
// [/snippet:format]

}  // namespace adapters
