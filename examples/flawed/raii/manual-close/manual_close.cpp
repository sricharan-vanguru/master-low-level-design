// FLAWED (intentional), CPP-06: manual cleanup. Every path out of the
// function must remember to call fclose; the early return and the exception
// path both forget, leaking the file handle (and possibly losing buffered
// text). No undefined behaviour, but a resource leak. Compiled but never run
// as a test. Corrected version: cpp/raii/file-handle.
#include <cstdio>
#include <stdexcept>
#include <string>

// [snippet:manual]
// FLAWED. Writes a two-line report to the file at `path`. Returns true if
// both lines were written, false if the file cannot be opened or `overdue`
// is negative, and throws std::invalid_argument if `overdue` is larger
// than `loans`. The file is opened first and the numbers checked later,
// so three paths leave the function while the file is open, and only one
// of them remembers to close it.
bool write_report(const char* path, int loans, int overdue) {
    // fopen opens (creating or emptying) the file for writing ("w") and
    // hands back a raw pointer to a C library handle, a std::FILE*. The
    // handle is a resource: the program must give it back with fclose.
    std::FILE* file = std::fopen(path, "w");
    // fopen returns nullptr when it fails. Nothing was opened, so there
    // is nothing to close: this early return is fine.
    if (file == nullptr) return false;

    // fprintf writes formatted text; %d is replaced by the int `loans`.
    // The C library keeps the text in a buffer in memory; it reaches the
    // disk when the buffer fills or when fclose flushes it.
    std::fprintf(file, "loans: %d\n", loans);
    // Path 2: the file is open, but this return skips the fclose at the
    // bottom. The handle leaks, and the buffered "loans" line may never be
    // written to disk.
    if (overdue < 0) return false;            // leak: fclose never called
    if (overdue > loans) {
        // Path 3: throwing also leaves the function at once, so the fclose
        // below is skipped in exactly the same way.
        throw std::invalid_argument("more overdue than loans");  // leak again
    }
    std::fprintf(file, "overdue: %d\n", overdue);

    // Path 1, the happy path: the only one that closes the file. Every
    // new early return or call that might throw adds another leaking path.
    std::fclose(file);                        // only the happy path gets here
    return true;
}
// [/snippet:manual]

int main() { return write_report("report.txt", 3, 1) ? 0 : 1; }
