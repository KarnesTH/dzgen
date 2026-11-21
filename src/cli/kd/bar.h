#pragma once

#include <string>

#include "theme.h"

namespace kd::cli {

enum class BarStyle { Block, Fine, Line, Ascii };

class Bar {
public:
    /// Draws a bar of `width` columns filled to `fraction` (0 to 1) in `color`, the rest muted.
    /// `Fine` adds an eighth block for the partial cell, `Ascii` draws `[###---]`.
    static std::string filled(double fraction, std::size_t width, BarStyle style, Rgb color);

    /// Draws an empty bar of `width` columns with a block of a quarter of the width that moves
    /// back and forth with `tick`.
    static std::string bouncing(std::size_t tick, std::size_t width, BarStyle style, Rgb color);
};

}