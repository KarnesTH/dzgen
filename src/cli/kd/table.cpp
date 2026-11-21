#include "table.h"

#include <algorithm>

#include "style.h"
#include "terminal.h"

namespace kd::cli {

namespace {

constexpr std::size_t Gap = 3;
constexpr std::size_t MinColumn = 4;

}

Table::Table(std::vector<std::string> headers, std::vector<Align> align)
    : headers_(std::move(headers)), align_(std::move(align)) {
    align_.resize(headers_.size(), Align::Left);
}

void Table::addRow(std::vector<std::string> cells) {
    cells.resize(headers_.size());
    rows_.push_back(std::move(cells));
}

void Table::setFooter(std::vector<std::string> cells) {
    cells.resize(headers_.size());
    footer_ = std::move(cells);
}

void Table::print() const {
    const auto columns = widths();
    std::vector<std::string> rules;
    for (const auto width : columns) {
        rules.push_back(Text::repeat("─", width));
    }
    const std::string rule = Style::paint(line(rules, columns), Theme::faint);

    std::string out = Style::paint(line(headers_, columns), Theme::muted) + "\n" + rule + "\n";
    for (const auto& row : rows_) {
        out += Style::paint(line(row, columns), Theme::text) + "\n";
    }
    if (!footer_.empty()) {
        out += rule + "\n" + Style::paint(line(footer_, columns), Theme::text, true) + "\n";
    }
    Terminal::write(out);
}

std::vector<std::size_t> Table::widths() const {
    std::vector<std::size_t> columns(headers_.size(), 0);
    const auto measure = [&columns](const std::vector<std::string>& cells) {
        for (std::size_t i = 0; i < cells.size(); ++i) {
            columns[i] = std::max(columns[i], Text::width(cells[i]));
        }
    };
    measure(headers_);
    for (const auto& row : rows_) {
        measure(row);
    }
    measure(footer_);

    const std::size_t available = Terminal::width() - 1;
    auto total = [&columns] {
        std::size_t sum = 0;
        for (const auto width : columns) {
            sum += width + Gap;
        }
        return sum - Gap;
    };
    while (!columns.empty() && total() > available) {
        auto widest = std::max_element(columns.begin(), columns.end());
        if (*widest <= MinColumn) {
            break;
        }
        --*widest;
    }
    return columns;
}

std::string Table::line(const std::vector<std::string>& cells, const std::vector<std::size_t>& widths) const {
    std::string out;
    for (std::size_t i = 0; i < widths.size(); ++i) {
        if (i > 0) {
            out += std::string(Gap, ' ');
        }
        const bool last = i + 1 == widths.size();
        const std::string& cell = i < cells.size() ? cells[i] : std::string();
        out += last && align_[i] == Align::Left ? Text::truncate(cell, widths[i]) : Text::pad(cell, widths[i], align_[i]);
    }
    return out;
}

}