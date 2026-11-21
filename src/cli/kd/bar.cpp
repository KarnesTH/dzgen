#include "bar.h"

#include <algorithm>
#include <array>
#include <cmath>

#include "style.h"
#include "text.h"

namespace kd::cli {

namespace {

struct Glyphs {
    std::string_view full;
    std::string_view empty;
};

Glyphs glyphs(BarStyle style) {
    switch (style) {
    case BarStyle::Line: return {"━", "━"};
    case BarStyle::Ascii: return {"#", "-"};
    case BarStyle::Block:
    case BarStyle::Fine: break;
    }
    return {"█", "░"};
}

std::string frame(BarStyle style, const std::string& inner) {
    return style == BarStyle::Ascii ? "[" + inner + "]" : inner;
}

}

std::string Bar::filled(double fraction, std::size_t width, BarStyle style, Rgb color) {
    static constexpr std::array<std::string_view, 8> eighths{"", "▏", "▎", "▍", "▌", "▋", "▊", "▉"};
    const auto [full, empty] = glyphs(style);
    const double cells = std::clamp(fraction, 0.0, 1.0) * static_cast<double>(width);
    std::size_t done = static_cast<std::size_t>(cells);
    std::string partial;
    if (style == BarStyle::Fine && done < width) {
        partial = eighths[static_cast<std::size_t>((cells - std::floor(cells)) * 8)];
    }
    const std::size_t rest = width - done - (partial.empty() ? 0 : 1);
    const std::string fill = Text::repeat(full, done) + partial;
    const std::string remaining = style == BarStyle::Fine ? std::string(rest, ' ') : Text::repeat(empty, rest);
    return frame(style, Style::paint(fill, color) + Style::paint(remaining, Theme::faint));
}

std::string Bar::bouncing(std::size_t tick, std::size_t width, BarStyle style, Rgb color) {
    const auto [full, empty] = glyphs(style);
    const std::size_t block = std::max<std::size_t>(width / 4, 1);
    const std::size_t range = width - block;
    const std::size_t step = range == 0 ? 0 : tick % (2 * range);
    const std::size_t start = step <= range ? step : 2 * range - step;
    const std::string emptyGlyph(style == BarStyle::Fine ? " " : empty);
    return frame(style, Style::paint(Text::repeat(emptyGlyph, start), Theme::faint) + Style::paint(Text::repeat(full, block), color) +
                            Style::paint(Text::repeat(emptyGlyph, width - start - block), Theme::faint));
}

}