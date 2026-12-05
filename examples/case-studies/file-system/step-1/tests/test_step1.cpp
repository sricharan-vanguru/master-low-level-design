// Step 1: paths, mkdir, ls, write, read, mv, and rm. Tests are named after
// the acceptance criteria on the CS-17 page (ac_<group>_<number>).

#include <ostream>
#include <string>
#include <string_view>
#include <vector>

#include "file_system.hpp"
#include "lld_test.hpp"

using namespace memfs;

namespace memfs {
std::ostream& operator<<(std::ostream& out, Error error) { return out << to_string(error); }
}  // namespace memfs

namespace {

// [snippet:test-helpers]
// The names in a directory as one string, directories marked with '/':
// "a.txt docs/". "?" and the error if ls refused.
std::string names(const FileSystem& fs, std::string_view path) {
    auto listed = fs.ls(path);
    if (!listed.ok()) return "?" + std::string{to_string(listed.error())};
    std::string out;
    for (const Entry& entry : listed.value()) {
        if (!out.empty()) out += ' ';
        out += entry.name;
        if (entry.kind == Kind::directory) out += '/';
    }
    return out;
}

// The whole tree as text: every path, and each file's bytes. Two equal
// snapshots mean the tree did not change. The recursion is fine here: the
// test trees are a few levels deep.
std::string snapshot(const FileSystem& fs, const std::string& path = "/") {
    std::string out;
    for (const Entry& entry : fs.ls(path).value()) {
        std::string child = join(path, entry.name);
        if (entry.kind == Kind::directory) {
            out += child + "/\n" + snapshot(fs, child);
        } else {
            out += child + " = " + fs.read(child).value() + "\n";
        }
    }
    return out;
}

// A trace as one string: "part>outcome" pairs separated by " | ".
std::string traced(const FileSystem& fs, std::string_view path) {
    std::string out;
    for (const Step& step : fs.trace(path)) {
        if (!out.empty()) out += " | ";
        out += step.part + ">" + step.outcome;
    }
    return out;
}

// /docs/a.txt, /docs/notes/b.txt, /tmp
void build(FileSystem& fs) {
    LLD_CHECK(fs.mkdir("/docs").ok());
    LLD_CHECK(fs.mkdir("/docs/notes").ok());
    LLD_CHECK(fs.mkdir("/tmp").ok());
    LLD_CHECK(fs.write("/docs/a.txt", "alpha").ok());
    LLD_CHECK(fs.write("/docs/notes/b.txt", "beta").ok());
}
// [/snippet:test-helpers]

}  // namespace

// ---- AC-1: paths ----------------------------------------------------------

// [snippet:path-tests]
LLD_TEST(ac_1_1_paths_must_be_absolute_and_not_empty) {
    FileSystem fs;
    LLD_CHECK_EQ(fs.mkdir("docs").error(), Error::invalid_path);
    LLD_CHECK_EQ(fs.mkdir("").error(), Error::invalid_path);
    LLD_CHECK_EQ(fs.read("a.txt").error(), Error::invalid_path);
    LLD_CHECK_EQ(fs.mkdir(std::string_view{"/a\0b", 4}).error(), Error::invalid_path);
    LLD_CHECK_EQ(names(fs, "/"), "");
}

LLD_TEST(ac_1_2_repeated_and_trailing_slashes_are_ignored) {
    FileSystem fs;
    build(fs);
    LLD_CHECK_EQ(fs.read("//docs///a.txt").value(), "alpha");
    LLD_CHECK_EQ(names(fs, "/docs/notes/"), "b.txt");
    LLD_CHECK(fs.mkdir("/tmp//x/").ok());
    LLD_CHECK_EQ(names(fs, "/tmp"), "x/");
}

LLD_TEST(ac_1_3_dot_stays_and_dot_dot_goes_to_the_parent) {
    FileSystem fs;
    build(fs);
    LLD_CHECK_EQ(fs.read("/docs/./notes/../a.txt").value(), "alpha");
    LLD_CHECK_EQ(fs.read("/docs/notes/../../docs/notes/b.txt").value(), "beta");
    LLD_CHECK_EQ(names(fs, "/docs/.."), "docs/ tmp/");
    LLD_CHECK(fs.write("/tmp/../docs/./c.txt", "gamma").ok());
    LLD_CHECK_EQ(fs.read("/docs/c.txt").value(), "gamma");
}

LLD_TEST(ac_1_4_dot_dot_above_the_root_is_refused) {
    FileSystem fs;
    build(fs);
    LLD_CHECK_EQ(fs.ls("/..").error(), Error::invalid_path);
    LLD_CHECK_EQ(fs.read("/docs/../../docs/a.txt").error(), Error::invalid_path);
    LLD_CHECK_EQ(fs.mkdir("/../x").error(), Error::invalid_path);
}

LLD_TEST(ac_1_5_a_file_has_no_parts_below_it) {
    FileSystem fs;
    build(fs);
    LLD_CHECK_EQ(fs.read("/docs/a.txt/x").error(), Error::not_a_directory);
    LLD_CHECK_EQ(fs.ls("/docs/a.txt/..").error(), Error::not_a_directory);
    LLD_CHECK_EQ(fs.ls("/docs/a.txt/.").error(), Error::not_a_directory);
    LLD_CHECK_EQ(fs.read("/docs/missing/..").error(), Error::not_found);
}

LLD_TEST(ac_1_6_names_are_not_empty_dots_or_holding_a_slash) {
    LLD_CHECK(is_valid_name("a.txt"));
    LLD_CHECK(is_valid_name("..."));
    LLD_CHECK(!is_valid_name(""));
    LLD_CHECK(!is_valid_name("."));
    LLD_CHECK(!is_valid_name(".."));
    LLD_CHECK(!is_valid_name("a/b"));
    LLD_CHECK(!is_valid_name(std::string_view{"a\0b", 3}));
}

LLD_TEST(ac_1_7_a_change_must_name_its_entry_with_a_real_name) {
    FileSystem fs;
    build(fs);
    const std::string before = snapshot(fs);
    LLD_CHECK_EQ(fs.mkdir("/docs/..").error(), Error::invalid_path);
    LLD_CHECK_EQ(fs.mkdir("/docs/.").error(), Error::invalid_path);
    LLD_CHECK_EQ(fs.write("/docs/notes/..", "x").error(), Error::invalid_path);
    LLD_CHECK_EQ(fs.rm("/docs/notes/..", Recursive::yes).error(), Error::invalid_path);
    LLD_CHECK_EQ(fs.mv("/docs/.", "/tmp/d").error(), Error::invalid_path);
    LLD_CHECK_EQ(fs.mv("/docs/a.txt", "/tmp/.").error(), Error::invalid_path);
    LLD_CHECK_EQ(snapshot(fs), before);
}

LLD_TEST(ac_1_8_trace_shows_each_part_and_where_it_leads) {
    FileSystem fs;
    build(fs);
    LLD_CHECK_EQ(traced(fs, "/docs//./notes/../notes/b.txt"),
                 "/>/ | docs>/docs | .>/docs | notes>/docs/notes | ..>/docs | "
                 "notes>/docs/notes | b.txt>/docs/notes/b.txt");
    LLD_CHECK_EQ(traced(fs, "/"), "/>/");
    LLD_CHECK_EQ(traced(fs, "/docs/nope/x"),
                 "/>/ | docs>/docs | nope>error: 'nope' does not exist in /docs");
    LLD_CHECK_EQ(traced(fs, "/.."), "/>/ | ..>error: '..' at / would go above the root, "
                                    "which has no parent");
    LLD_CHECK_EQ(traced(fs, "/docs/a.txt/.."),
                 "/>/ | docs>/docs | a.txt>/docs/a.txt | ..>error: /docs/a.txt is a file, "
                 "so it has no '..'");
    LLD_CHECK_EQ(traced(fs, "docs"), "docs>error: 'docs' does not start with '/' "
                                     "(paths are absolute)");
}
// [/snippet:path-tests]

// ---- AC-2: mkdir ----------------------------------------------------------

LLD_TEST(ac_2_1_mkdir_creates_an_empty_directory) {
    FileSystem fs;
    LLD_CHECK(fs.mkdir("/docs").ok());
    LLD_CHECK_EQ(names(fs, "/"), "docs/");
    LLD_CHECK_EQ(names(fs, "/docs"), "");
    LLD_CHECK(fs.consistent());
}

LLD_TEST(ac_2_2_mkdir_refuses_a_name_that_is_taken) {
    FileSystem fs;
    build(fs);
    LLD_CHECK_EQ(fs.mkdir("/docs").error(), Error::already_exists);
    LLD_CHECK_EQ(fs.mkdir("/docs/a.txt").error(), Error::already_exists);
    LLD_CHECK_EQ(fs.mkdir("/").error(), Error::already_exists);
    LLD_CHECK_EQ(fs.read("/docs/a.txt").value(), "alpha");
}

LLD_TEST(ac_2_3_mkdir_without_parents_needs_the_parent) {
    FileSystem fs;
    build(fs);
    const auto missing = fs.mkdir("/x/y");
    LLD_CHECK_EQ(missing.error(), Error::not_found);
    LLD_CHECK_EQ(missing.reason(), "'x' does not exist in /");
    LLD_CHECK_EQ(fs.mkdir("/docs/a.txt/y").error(), Error::not_a_directory);
    LLD_CHECK_EQ(names(fs, "/"), "docs/ tmp/");
}

LLD_TEST(ac_2_4_mkdir_with_parents_creates_every_missing_directory) {
    FileSystem fs;
    build(fs);
    LLD_CHECK(fs.mkdir("/docs/x/y/z", Parents::create).ok());
    LLD_CHECK_EQ(names(fs, "/docs"), "a.txt notes/ x/");
    LLD_CHECK_EQ(names(fs, "/docs/x/y"), "z/");
    LLD_CHECK(fs.mkdir("/a/b", Parents::create).ok());
    LLD_CHECK_EQ(names(fs, "/a"), "b/");
    LLD_CHECK(fs.consistent());
    // ".." works through the new directories, so their parent pointers are set.
    LLD_CHECK_EQ(names(fs, "/docs/x/y/z/../../.."), "a.txt notes/ x/");
}

LLD_TEST(ac_2_5_mkdir_with_parents_accepts_an_existing_directory_only) {
    FileSystem fs;
    build(fs);
    LLD_CHECK(fs.mkdir("/docs/notes", Parents::create).ok());
    LLD_CHECK(fs.mkdir("/", Parents::create).ok());
    LLD_CHECK(fs.mkdir("/docs/./notes/..", Parents::create).ok());
    LLD_CHECK_EQ(fs.mkdir("/docs/a.txt", Parents::create).error(), Error::already_exists);
    LLD_CHECK_EQ(names(fs, "/docs/notes"), "b.txt");
}

LLD_TEST(ac_2_6_mkdir_with_parents_changes_nothing_when_it_refuses) {
    FileSystem fs;
    build(fs);
    const std::string before = snapshot(fs);
    LLD_CHECK_EQ(fs.mkdir("/docs/a.txt/x/y", Parents::create).error(), Error::not_a_directory);
    LLD_CHECK_EQ(fs.mkdir("/new/x/../y", Parents::create).error(), Error::invalid_path);
    LLD_CHECK_EQ(fs.mkdir("/new/./y", Parents::create).error(), Error::invalid_path);
    LLD_CHECK_EQ(fs.mkdir("/../new", Parents::create).error(), Error::invalid_path);
    LLD_CHECK_EQ(snapshot(fs), before);
}

// ---- AC-3: ls -------------------------------------------------------------

LLD_TEST(ac_3_1_ls_is_sorted_by_name_in_byte_order) {
    FileSystem fs;
    for (const char* name : {"/b", "/a", "/B", "/a-c", "/10", "/9"}) {
        LLD_CHECK(fs.write(name, "").ok());
    }
    LLD_CHECK(fs.mkdir("/c").ok());
    // Byte order: digits, then capitals, then small letters; "10" before "9".
    LLD_CHECK_EQ(names(fs, "/"), "10 9 B a a-c b c/");
}

LLD_TEST(ac_3_2_ls_of_a_file_lists_the_file) {
    FileSystem fs;
    build(fs);
    LLD_CHECK_EQ(names(fs, "/docs/notes/b.txt"), "b.txt");
    LLD_CHECK_EQ(names(fs, "/tmp"), "");
}

LLD_TEST(ac_3_3_ls_refuses_a_missing_path) {
    FileSystem fs;
    build(fs);
    LLD_CHECK_EQ(fs.ls("/nope").error(), Error::not_found);
    LLD_CHECK_EQ(fs.ls("/docs/notes/nope").reason(), "'nope' does not exist in /docs/notes");
}

// ---- AC-4: write and read -------------------------------------------------

LLD_TEST(ac_4_1_write_creates_a_file_and_read_returns_its_bytes) {
    FileSystem fs;
    LLD_CHECK(fs.write("/a.txt", "hello").ok());
    LLD_CHECK_EQ(fs.read("/a.txt").value(), "hello");
    LLD_CHECK(fs.write("/empty", "").ok());
    LLD_CHECK_EQ(fs.read("/empty").value(), "");
    LLD_CHECK(fs.consistent());
}

LLD_TEST(ac_4_2_write_overwrites_and_append_extends) {
    FileSystem fs;
    LLD_CHECK(fs.write("/a.txt", "hello").ok());
    LLD_CHECK(fs.write("/a.txt", "bye").ok());
    LLD_CHECK_EQ(fs.read("/a.txt").value(), "bye");
    LLD_CHECK(fs.write("/a.txt", " now", WriteMode::append).ok());
    LLD_CHECK_EQ(fs.read("/a.txt").value(), "bye now");
    LLD_CHECK(fs.write("/a.txt", "", WriteMode::overwrite).ok());
    LLD_CHECK_EQ(fs.read("/a.txt").value(), "");
}

LLD_TEST(ac_4_3_append_to_a_missing_file_creates_it) {
    FileSystem fs;
    LLD_CHECK(fs.write("/log", "one", WriteMode::append).ok());
    LLD_CHECK(fs.write("/log", ",two", WriteMode::append).ok());
    LLD_CHECK_EQ(fs.read("/log").value(), "one,two");
}

LLD_TEST(ac_4_4_write_refuses_directories_and_missing_parents) {
    FileSystem fs;
    build(fs);
    const std::string before = snapshot(fs);
    LLD_CHECK_EQ(fs.write("/docs", "x").error(), Error::is_a_directory);
    LLD_CHECK_EQ(fs.write("/docs/notes", "x", WriteMode::append).error(), Error::is_a_directory);
    LLD_CHECK_EQ(fs.write("/", "x").error(), Error::is_a_directory);
    LLD_CHECK_EQ(fs.write("/nope/a.txt", "x").error(), Error::not_found);
    LLD_CHECK_EQ(fs.write("/docs/a.txt/b", "x").error(), Error::not_a_directory);
    LLD_CHECK_EQ(snapshot(fs), before);
}

LLD_TEST(ac_4_5_read_refuses_directories_and_missing_files) {
    FileSystem fs;
    build(fs);
    LLD_CHECK_EQ(fs.read("/docs").error(), Error::is_a_directory);
    LLD_CHECK_EQ(fs.read("/").error(), Error::is_a_directory);
    LLD_CHECK_EQ(fs.read("/docs/z.txt").error(), Error::not_found);
}

// ---- AC-5: mv -------------------------------------------------------------

// [snippet:mv-tests]
LLD_TEST(ac_5_1_mv_renames_in_place) {
    FileSystem fs;
    build(fs);
    LLD_CHECK(fs.mv("/docs/a.txt", "/docs/z.txt").ok());
    LLD_CHECK_EQ(names(fs, "/docs"), "notes/ z.txt");
    LLD_CHECK_EQ(fs.read("/docs/z.txt").value(), "alpha");
    LLD_CHECK(fs.mv("/docs/notes", "/docs/n").ok());
    LLD_CHECK_EQ(fs.read("/docs/n/b.txt").value(), "beta");
    LLD_CHECK(fs.consistent());
}

LLD_TEST(ac_5_2_mv_moves_a_directory_with_everything_below_it) {
    FileSystem fs;
    build(fs);
    LLD_CHECK(fs.mv("/docs/notes", "/tmp/kept").ok());
    LLD_CHECK_EQ(names(fs, "/docs"), "a.txt");
    LLD_CHECK_EQ(fs.read("/tmp/kept/b.txt").value(), "beta");
    // ".." from the moved directory now leads to its new parent.
    LLD_CHECK_EQ(names(fs, "/tmp/kept/.."), "kept/");
    LLD_CHECK_EQ(traced(fs, "/tmp/kept/b.txt/../.."),
                 "/>/ | tmp>/tmp | kept>/tmp/kept | b.txt>/tmp/kept/b.txt | "
                 "..>error: /tmp/kept/b.txt is a file, so it has no '..'");
    LLD_CHECK_EQ(traced(fs, "/tmp/kept/.."), "/>/ | tmp>/tmp | kept>/tmp/kept | ..>/tmp");
    LLD_CHECK(fs.consistent());
}

LLD_TEST(ac_5_3_mv_moves_up_and_across) {
    FileSystem fs;
    build(fs);
    LLD_CHECK(fs.mv("/docs/notes/b.txt", "/b.txt").ok());
    LLD_CHECK(fs.mv("/docs", "/tmp/docs").ok());
    LLD_CHECK(fs.mv("/tmp/docs/notes", "/notes").ok());
    LLD_CHECK_EQ(snapshot(fs), "/b.txt = beta\n/notes/\n/tmp/\n/tmp/docs/\n"
                               "/tmp/docs/a.txt = alpha\n");
    LLD_CHECK(fs.consistent());
}

LLD_TEST(ac_5_4_mv_refuses_a_directory_into_itself_or_below_it) {
    FileSystem fs;
    build(fs);
    const std::string before = snapshot(fs);
    LLD_CHECK_EQ(fs.mv("/docs", "/docs/inner").error(), Error::into_itself);
    LLD_CHECK_EQ(fs.mv("/docs", "/docs/notes/inner").error(), Error::into_itself);
    LLD_CHECK_EQ(fs.mv("/docs", "/docs/notes/../x").error(), Error::into_itself);
    LLD_CHECK_EQ(snapshot(fs), before);
    LLD_CHECK(fs.consistent());
}

LLD_TEST(ac_5_5_mv_never_replaces_an_existing_entry) {
    FileSystem fs;
    build(fs);
    LLD_CHECK(fs.write("/tmp/a.txt", "other").ok());
    const std::string before = snapshot(fs);
    LLD_CHECK_EQ(fs.mv("/docs/a.txt", "/tmp/a.txt").error(), Error::already_exists);  // file
    LLD_CHECK_EQ(fs.mv("/docs/a.txt", "/tmp").error(), Error::already_exists);  // a directory
    LLD_CHECK_EQ(fs.mv("/docs", "/docs").error(), Error::already_exists);       // itself
    LLD_CHECK_EQ(fs.mv("/docs", "/").error(), Error::already_exists);           // the root
    LLD_CHECK_EQ(snapshot(fs), before);
}

LLD_TEST(ac_5_6_mv_refuses_bad_sources_and_destinations) {
    FileSystem fs;
    build(fs);
    const std::string before = snapshot(fs);
    LLD_CHECK_EQ(fs.mv("/nope", "/x").error(), Error::not_found);
    LLD_CHECK_EQ(fs.mv("/docs/a.txt", "/nope/a.txt").error(), Error::not_found);
    LLD_CHECK_EQ(fs.mv("/docs/a.txt", "/docs/notes/b.txt/a").error(), Error::not_a_directory);
    LLD_CHECK_EQ(fs.mv("/", "/x").error(), Error::is_root);
    LLD_CHECK_EQ(fs.mv("docs", "/x").error(), Error::invalid_path);
    LLD_CHECK_EQ(fs.mv("/docs", "x").error(), Error::invalid_path);
    LLD_CHECK_EQ(snapshot(fs), before);
}
// [/snippet:mv-tests]

// ---- AC-6: rm -------------------------------------------------------------

LLD_TEST(ac_6_1_rm_removes_a_file_and_an_empty_directory) {
    FileSystem fs;
    build(fs);
    LLD_CHECK(fs.rm("/docs/a.txt").ok());
    LLD_CHECK(fs.rm("/tmp").ok());
    LLD_CHECK_EQ(names(fs, "/"), "docs/");
    LLD_CHECK_EQ(names(fs, "/docs"), "notes/");
    LLD_CHECK(fs.rm("/docs/notes/b.txt", Recursive::yes).ok());  // the flag is fine on a file
    LLD_CHECK_EQ(names(fs, "/docs/notes"), "");
    LLD_CHECK(fs.consistent());
}

LLD_TEST(ac_6_2_rm_refuses_a_non_empty_directory_without_the_flag) {
    FileSystem fs;
    build(fs);
    const std::string before = snapshot(fs);
    LLD_CHECK_EQ(fs.rm("/docs").error(), Error::not_empty);
    LLD_CHECK_EQ(fs.rm("/docs/notes").error(), Error::not_empty);
    LLD_CHECK_EQ(snapshot(fs), before);
}

LLD_TEST(ac_6_3_rm_recursive_removes_everything_below) {
    FileSystem fs;
    build(fs);
    LLD_CHECK(fs.rm("/docs", Recursive::yes).ok());
    LLD_CHECK_EQ(names(fs, "/"), "tmp/");
    LLD_CHECK_EQ(fs.read("/docs/notes/b.txt").error(), Error::not_found);
    LLD_CHECK(fs.consistent());
}

LLD_TEST(ac_6_4_rm_refuses_the_root_and_missing_entries) {
    FileSystem fs;
    build(fs);
    const std::string before = snapshot(fs);
    LLD_CHECK_EQ(fs.rm("/", Recursive::yes).error(), Error::is_root);
    LLD_CHECK_EQ(fs.rm("//").error(), Error::is_root);
    LLD_CHECK_EQ(fs.rm("/nope").error(), Error::not_found);
    LLD_CHECK_EQ(fs.rm("/docs/a.txt/x").error(), Error::not_a_directory);
    LLD_CHECK_EQ(snapshot(fs), before);
}

// ---- AC-7: refusals and the whole tree --------------------------------------

LLD_TEST(ac_7_1_every_refusal_has_a_code_and_a_reason) {
    FileSystem fs;
    build(fs);
    const std::vector<Status> refused{
        fs.mkdir("x"),        fs.mkdir("/docs"),       fs.write("/docs", "x"),
        fs.mv("/docs", "/docs/x"), fs.rm("/docs"),     fs.rm("/"),
        fs.mkdir("/nope/x"),  fs.mkdir("/docs/a.txt/x"),
    };
    for (const Status& status : refused) {
        LLD_CHECK(!status.ok());
        LLD_CHECK(status.error() != Error::none);
        LLD_CHECK(!status.reason().empty());
    }
    const Status worked = fs.mkdir("/new");
    LLD_CHECK_EQ(worked.error(), Error::none);
    LLD_CHECK(worked.reason().empty());
}

LLD_TEST(ac_7_2_a_mixed_session_keeps_the_tree_consistent) {
    FileSystem fs;
    build(fs);
    LLD_CHECK(fs.mkdir("/a/b/c", Parents::create).ok());
    LLD_CHECK(fs.write("/a/b/c/f", "1").ok());
    LLD_CHECK(fs.mv("/a/b", "/docs/notes/b").ok());
    LLD_CHECK(fs.mv("/docs/notes", "/a/notes").ok());
    LLD_CHECK(fs.write("/a/notes/b/c/f", "2", WriteMode::append).ok());
    LLD_CHECK(fs.rm("/docs", Recursive::yes).ok());
    LLD_CHECK(fs.consistent());
    LLD_CHECK_EQ(snapshot(fs), "/a/\n/a/notes/\n/a/notes/b/\n/a/notes/b/c/\n"
                               "/a/notes/b/c/f = 12\n/a/notes/b.txt = beta\n/tmp/\n");
}
