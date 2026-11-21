#pragma once

#include <string>
#include <string_view>

#include "theme.h"

namespace kd::cli {

class Style {
public:
    /// Wraps text in a truecolor foreground (and bold) sequence plus reset. Without colors the
    /// text is returned unchanged.
    static std::string paint(std::string_view text, Rgb color, bool bold = false);

    /// Wraps text in bold plus reset, unchanged without colors.
    static std::string bold(std::string_view text);

    /// Wraps text in reverse video plus reset, a space without colors stays a space.
    static std::string inverse(std::string_view text);
};

}