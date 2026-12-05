#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "cell.hpp"
#include "raii.hpp"
#include "row_format.hpp"
#include "table.hpp"

int main() {
    // [snippet:cells]
    // Different types in one row: each converts to a Cell.
    // A table is a vector of rows, and a row is a vector of Cells. The inner
    // braces are one row each. Label{"item"} makes a Label, and because
    // Cell's constructor is not `explicit`, the compiler turns it into a
    // Cell where the vector expects one. The first row is the header.
    const std::vector<std::vector<Cell>> rows{
        {Label{"item"}, Label{"price"}, Label{"change"}},
        {Label{"kettle"}, Money{2499}, Percent{5}},
        {Label{"lamp, desk"}, Money{1250}, Percent{-10}},
    };
    // [/snippet:cells]

    // [snippet:policy-usage]
    // The angle brackets pick the policy when the program is compiled:
    // two different types, built from the same RowWriter template.
    RowWriter<CsvFormat> csv;
    RowWriter<PlainFormat> plain;
    // `const std::vector<Cell>&` reads each row in place, without copying it.
    for (const std::vector<Cell>& row : rows) {
        csv.add(row);
        plain.add(row);
    }
    // [/snippet:policy-usage]
    std::cout << "csv:\n" << csv.text() << "plain:\n" << plain.text();

    // [snippet:pimpl-usage]
    // Used like any other class: nothing here can see the Impl or its members.
    TableFormatter table;
    for (const std::vector<Cell>& row : rows) {
        // The table stores text, so turn each Cell of the row into a string.
        std::vector<std::string> texts;
        for (const Cell& cell : row) {
            texts.push_back(cell.text());
        }
        // add_row takes its row by value. std::move hands over the vector's
        // contents instead of copying them; texts is not used again.
        table.add_row(std::move(texts));
    }
    std::cout << "aligned:\n" << table.render();
    // [/snippet:pimpl-usage]

    // [snippet:raii-usage]
    // The braces make a scope: `file` lives from its declaration to the
    // closing brace, and its destructor runs there however the block ends.
    {
        TempFile file;  // opened here
        file.write(csv.text());
        const std::string back = file.read_all();
        std::cout << "read back from a temporary file: " << (back == csv.text() ? "the same text" : "different text")
                  << '\n';
    }  // closed here, and so removed, also if something above throws and is caught further up
    // [/snippet:raii-usage]

    // [snippet:value-semantics]
    // A Cell behaves like an int or a std::string: copies are independent.
    const Cell price = Money{2499};
    Cell copy = price;  // a deep copy: its own Money
    // Percent{5} first becomes a temporary Cell, which is then moved into
    // copy; the Money that copy held is destroyed. price is untouched.
    copy = Percent{5};  // now holds a different type
    std::cout << "the original keeps its value: " << price.text() << ", the copy now holds: " << copy.text() << '\n';
    // [/snippet:value-semantics]
}
