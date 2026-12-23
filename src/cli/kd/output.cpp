#include "output.h"

#include <algorithm>

#include "style.h"
#include "terminal.h"
#include "text.h"

namespace kd::cli {

namespace {

constexpr std::size_t SectionWidth = 64;
constexpr std::size_t LabelWidth = 10;

}

void Output::banner(std::span<const std::array<std::string_view, 3>> logo, std::string_view subtitle) {
    constexpr std::array<Rgb, 3> colors{Theme::text, Theme::muted, Theme::accent};
    std::string out;
    for (const auto& parts : logo) {
        for (std::size_t i = 0; i < parts.size(); ++i) {
            if (!parts[i].empty()) {
                out += Style::paint(parts[i], colors[i], true);
            }
        }
        out += "\n";
    }
    if (!subtitle.empty()) {
        out += Style::paint(subtitle, Theme::muted) + "\n";
    }
    Terminal::write(out + "\n");
}

void Output::section(std::string_view title, std::string_view detail) {
    const std::size_t width = std::min(Terminal::width(), SectionWidth);
    const std::size_t used = Text::width(title) + 4;
    const std::size_t rest = width > used + 3 ? width - used : 3;
    std::string line = Style::paint("━━ " + std::string(title) + " " + Text::repeat("━", rest), Theme::accent, true);
    if (!detail.empty()) {
        line += "  " + Style::paint(detail, Theme::muted);
    }
    Terminal::write("\n" + line + "\n\n");
}

void Output::success(std::string_view text, std::string_view detail) {
    Terminal::write(status(Mark::Success, text, detail));
}

void Output::error(std::string_view text, std::string_view detail) {
    Terminal::writeError("\n" + status(Mark::Error, text, detail));
}

void Output::warn(std::string_view text, std::string_view detail) {
    Terminal::write(status(Mark::Warning, text, detail));
}

void Output::info(std::string_view text, std::string_view detail) {
    Terminal::write(status(Mark::Info, text, detail));
}

void Output::value(std::string_view text) {
    Terminal::write("  " + Style::paint(text, Theme::info) + "\n\n");
}

void Output::note(std::string_view text, std::string_view detail) {
    std::string line = "  " + Style::paint(text, Theme::muted);
    if (!detail.empty()) {
        line += "  " + Style::paint(detail, Theme::muted);
    }
    Terminal::write(line + "\n");
}

void Output::muted(std::string_view text) {
    Terminal::write("  " + Style::paint(text, Theme::muted) + "\n");
}

void Output::item(std::string_view text, std::string_view detail) {
    std::string line = "  " + Style::paint("•", Theme::accent) + " " + Style::paint(text, Theme::text);
    if (!detail.empty()) {
        line += "  " + Style::paint("(" + std::string(detail) + ")", Theme::muted);
    }
    Terminal::write(line + "\n");
}

void Output::detail(std::string_view label, std::string_view value) {
    Terminal::write(detailLine(label, value, LabelWidth));
}

void Output::keyValue(std::span<const std::pair<std::string, std::string>> rows) {
    std::size_t width = LabelWidth;
    for (const auto& [key, value] : rows) {
        width = std::max(width, Text::width(key) + 2);
    }
    std::string out;
    for (const auto& [key, value] : rows) {
        out += detailLine(key, value, width);
    }
    Terminal::write(out);
}

std::string Output::status(Mark mark, std::string_view text, std::string_view detail) {
    std::string line = Style::mark(mark) + " " + Style::paint(text, Theme::text);
    if (!detail.empty()) {
        line += "  " + Style::paint(detail, Theme::muted);
    }
    return line + "\n";
}

std::string Output::detailLine(std::string_view label, std::string_view value, std::size_t width) {
    return "    " + Style::paint(Text::pad(label, width), Theme::muted) + Style::paint(value, Theme::text) + "\n";
}

}