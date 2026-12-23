#pragma once

#include <array>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#include "style.h"

namespace kd::cli {

class Output {
public:
    /// Prints every logo line bold as `{head, separator, tail}` in text, muted and accent, the
    /// subtitle muted below and an empty line.
    static void banner(std::span<const std::array<std::string_view, 3>> logo, std::string_view subtitle = {});

    /// Prints an empty line, `━━ title ━━━…` in bold accent filled to the terminal width (at most 64
    /// columns) with the detail muted behind it, and another empty line.
    static void section(std::string_view title, std::string_view detail = {});

    /// Prints the success mark, the text and the detail muted.
    static void success(std::string_view text, std::string_view detail = {});

    /// Prints an empty line and the error mark, the text and the detail muted to stderr.
    static void error(std::string_view text, std::string_view detail = {});

    /// Prints the warning mark, the text and the detail muted.
    static void warn(std::string_view text, std::string_view detail = {});

    /// Prints the info mark, the text and the detail muted.
    static void info(std::string_view text, std::string_view detail = {});

    /// Prints the text in info indented by two and an empty line.
    static void value(std::string_view text);

    /// Prints the text and the detail muted, indented by two.
    static void note(std::string_view text, std::string_view detail = {});

    /// Prints the text muted, indented by two.
    static void muted(std::string_view text);

    /// Prints `• text  (detail)` with an accent bullet and the detail muted, indented by two.
    static void item(std::string_view text, std::string_view detail = {});

    /// Prints a line indented by four with the label muted and padded to the label column.
    static void detail(std::string_view label, std::string_view value);

    /// Prints one detail line per row with the labels padded to the longest label plus two, at least to the
    /// label column.
    static void keyValue(std::span<const std::pair<std::string, std::string>> rows);

private:
    static std::string status(Mark mark, std::string_view text, std::string_view detail);

    static std::string detailLine(std::string_view label, std::string_view value, std::size_t width);
};

}