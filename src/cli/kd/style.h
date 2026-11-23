#pragma once

#include <string>
#include <string_view>

#include "theme.h"

namespace kd::cli {

enum class Mark { Success, Error, Warning, Info };

class Style {
public:
    /// Wraps text in a truecolor foreground (and bold) sequence plus reset. Without colors the
    /// text is returned unchanged.
    static std::string paint(std::string_view text, Rgb color, bool bold = false);

    /// Wraps text in bold plus reset, unchanged without colors.
    static std::string bold(std::string_view text);

    /// Wraps text in reverse video plus reset, a space without colors stays a space.
    static std::string inverse(std::string_view text);

    /// Returns a `▌` bar in the color of the mark (success accent, error red, warning yellow, info blue).
    /// Without colors the mark is written as `✓`, `✗`, `!` or `i`.
    static std::string mark(Mark mark);
};

}