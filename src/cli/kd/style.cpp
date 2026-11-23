#include "style.h"

#include "terminal.h"

namespace kd::cli {

std::string Style::paint(std::string_view text, Rgb color, bool bold) {
    if (!Terminal::colors()) {
        return std::string(text);
    }
    std::string out = bold ? "\033[1m" : "";
    out += "\033[38;2;" + std::to_string(color.r) + ";" + std::to_string(color.g) + ";" + std::to_string(color.b) + "m";
    out.append(text);
    out += "\033[0m";
    return out;
}

std::string Style::bold(std::string_view text) {
    if (!Terminal::colors()) {
        return std::string(text);
    }
    return "\033[1m" + std::string(text) + "\033[0m";
}

std::string Style::inverse(std::string_view text) {
    if (!Terminal::colors()) {
        return std::string(text);
    }
    return "\033[7m" + std::string(text) + "\033[0m";
}

std::string Style::mark(Mark mark) {
    if (!Terminal::colors()) {
        switch (mark) {
        case Mark::Success: return "✓";
        case Mark::Error: return "✗";
        case Mark::Warning: return "!";
        case Mark::Info: return "i";
        }
    }
    switch (mark) {
    case Mark::Success: return paint("▌", Theme::accent);
    case Mark::Error: return paint("▌", Theme::error);
    case Mark::Warning: return paint("▌", Theme::warning);
    case Mark::Info: return paint("▌", Theme::info);
    }
    return {};
}

}