#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace kd::cli {

enum class Align { Left, Right };

class Text {
public:
    /// Counts the visible columns of UTF-8 text: one per code point, ANSI escape sequences skipped.
    static std::size_t width(std::string_view text);

    /// Cuts text to `columns` visible columns and ends it with `…`. Escape sequences are kept, and a
    /// reset is appended when the text held any.
    static std::string truncate(std::string_view text, std::size_t columns);

    /// Fills text with spaces to `columns` visible columns on the right (left aligned) or on the
    /// left (right aligned). Longer text is truncated.
    static std::string pad(std::string_view text, std::size_t columns, Align align = Align::Left);

    /// Repeats `piece` `count` times.
    static std::string repeat(std::string_view piece, std::size_t count);

    /// Formats a number with one decimal, using a comma in German.
    static std::string decimal(double value);

    /// Formats a byte count as `B`, `KB`, `MB`, `GB` or `TB` with one decimal from KB on.
    static std::string bytes(std::uint64_t value);

    /// Formats seconds as `m:ss` or `h:mm:ss`.
    static std::string duration(std::uint64_t seconds);

    /// Groups the digits of a number in blocks of three with a space (German) or comma (English).
    static std::string grouped(std::uint64_t value);
};

}