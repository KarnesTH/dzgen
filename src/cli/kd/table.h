#pragma once

#include <string>
#include <vector>

#include "text.h"

namespace kd::cli {

class Table {
public:
    /// Creates a table with headers and one alignment per column (missing ones are left aligned).
    explicit Table(std::vector<std::string> headers, std::vector<Align> align = {});

    /// Adds a row. Missing cells stay empty, extra cells are ignored.
    void addRow(std::vector<std::string> cells);

    /// Sets a bold footer row printed below a second rule.
    void setFooter(std::vector<std::string> cells);

    /// Prints headers (muted), a rule, the rows and the footer. Columns take the width of their
    /// widest cell. When the table is wider than the terminal, the widest columns shrink and
    /// their cells end with `…`.
    void print() const;

private:
    std::vector<std::size_t> widths() const;
    std::string line(const std::vector<std::string>& cells, const std::vector<std::size_t>& widths) const;

    std::vector<std::string> headers_;
    std::vector<Align> align_;
    std::vector<std::vector<std::string>> rows_;
    std::vector<std::string> footer_;
};

}