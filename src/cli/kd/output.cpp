#include "output.h"

#include <algorithm>

#include "style.h"
#include "terminal.h"
#include "text.h"

namespace kd::cli {

namespace {

constexpr std::size_t SectionWidth = 72;

}

void Output::banner(std::span<const std::string_view> logo, std::string_view subtitle) {
    std::string out;
    for (const auto line : logo) {
        out += Style::paint(line, Theme::accent, true) + "\n";
    }
    if (!subtitle.empty()) {
        out += Style::paint(subtitle, Theme::muted) + "\n";
    }
    Terminal::write(out + "\n");
}

void Output::section(std::string_view title, std::string_view detail) {
    const std::size_t width = std::min(Terminal::width(), SectionWidth);
    std::string head = Style::paint("━━", Theme::accent) + " " + Style::paint(title, Theme::text, true);
    if (!detail.empty()) {
        head += " " + Style::paint("(" + std::string(detail) + ")", Theme::muted);
    }
    const std::size_t used = Text::width(head) + 1;
    const std::size_t rest = width > used + 2 ? width - used : 2;
    Terminal::write("\n" + head + " " + Style::paint(Text::repeat("━", rest), Theme::accent) + "\n");
}

void Output::success(std::string_view text, std::string_view detail) {
    Terminal::write(status("✔", "[ok]", Theme::success, text, detail));
}

void Output::error(std::string_view text, std::string_view detail) {
    Terminal::writeError(status("✖", "[error]", Theme::error, text, detail));
}

void Output::warn(std::string_view text, std::string_view detail) {
    Terminal::write(status("⚠", "[warn]", Theme::warning, text, detail));
}

void Output::info(std::string_view text, std::string_view detail) {
    Terminal::write(status("ℹ", "[info]", Theme::accent, text, detail));
}

void Output::note(std::string_view text, std::string_view detail) {
    Terminal::write(status("●", "[note]", Theme::accent, text, detail));
}

void Output::muted(std::string_view text) {
    Terminal::write(Style::paint("· " + std::string(text), Theme::muted) + "\n");
}

void Output::keyValue(std::span<const std::pair<std::string, std::string>> rows) {
    std::size_t keyWidth = 0;
    for (const auto& [key, value] : rows) {
        keyWidth = std::max(keyWidth, Text::width(key));
    }
    std::string out;
    for (const auto& [key, value] : rows) {
        out += Style::paint(Text::pad(key, keyWidth), Theme::muted) + "  " + Style::paint(value, Theme::text) + "\n";
    }
    Terminal::write(out);
}

std::string Output::status(std::string_view mark, std::string_view plain, const Rgb& color, std::string_view text,
                           std::string_view detail) {
    std::string line = Terminal::colors() ? Style::paint(mark, color) : std::string(plain);
    line += " " + Style::paint(text, Theme::text);
    if (!detail.empty()) {
        line += " " + Style::paint(detail, Theme::muted);
    }
    return line + "\n";
}

}