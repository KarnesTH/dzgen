#include "text.h"

#include <array>
#include <cstdio>

#include "texts.h"

namespace kd::cli {

namespace {

bool isContinuation(unsigned char byte) {
    return (byte & 0xC0) == 0x80;
}

std::size_t escapeLength(std::string_view text, std::size_t start) {
    if (start + 1 >= text.size() || text[start + 1] != '[') {
        return 1;
    }
    std::size_t end = start + 2;
    while (end < text.size() && (text[end] < 0x40 || text[end] > 0x7E)) {
        ++end;
    }
    return end < text.size() ? end - start + 1 : text.size() - start;
}

}

std::size_t Text::width(std::string_view text) {
    std::size_t columns = 0;
    for (std::size_t i = 0; i < text.size();) {
        if (text[i] == '\033') {
            i += escapeLength(text, i);
            continue;
        }
        if (!isContinuation(static_cast<unsigned char>(text[i]))) {
            ++columns;
        }
        ++i;
    }
    return columns;
}

std::string Text::truncate(std::string_view text, std::size_t columns) {
    if (width(text) <= columns) {
        return std::string(text);
    }
    std::string out;
    std::size_t visible = 0;
    bool escaped = false;
    const std::size_t keep = columns == 0 ? 0 : columns - 1;
    for (std::size_t i = 0; i < text.size();) {
        if (text[i] == '\033') {
            const std::size_t length = escapeLength(text, i);
            out.append(text.substr(i, length));
            escaped = true;
            i += length;
            continue;
        }
        const auto byte = static_cast<unsigned char>(text[i]);
        if (!isContinuation(byte)) {
            if (visible == keep) {
                break;
            }
            ++visible;
        }
        out.push_back(text[i]);
        ++i;
    }
    if (columns > 0) {
        out.append("…");
    }
    if (escaped) {
        out.append("\033[0m");
    }
    return out;
}

std::string Text::pad(std::string_view text, std::size_t columns, Align align) {
    const std::string cut = truncate(text, columns);
    const std::string fill(columns - width(cut), ' ');
    return align == Align::Left ? cut + fill : fill + cut;
}

std::string Text::repeat(std::string_view piece, std::size_t count) {
    std::string out;
    out.reserve(piece.size() * count);
    for (std::size_t i = 0; i < count; ++i) {
        out.append(piece);
    }
    return out;
}

std::string Text::decimal(double value) {
    std::array<char, 32> buffer{};
    std::snprintf(buffer.data(), buffer.size(), "%.1f", value);
    std::string out(buffer.data());
    if (Texts::get().german) {
        for (char& c : out) {
            if (c == '.') {
                c = ',';
            }
        }
    }
    return out;
}

std::string Text::bytes(std::uint64_t value) {
    static constexpr std::array<std::string_view, 5> units{"B", "KB", "MB", "GB", "TB"};
    if (value < 1024) {
        return std::to_string(value) + " B";
    }
    double scaled = static_cast<double>(value);
    std::size_t unit = 0;
    while (scaled >= 1024.0 && unit + 1 < units.size()) {
        scaled /= 1024.0;
        ++unit;
    }
    return decimal(scaled) + " " + std::string(units[unit]);
}

std::string Text::duration(std::uint64_t seconds) {
    std::array<char, 32> buffer{};
    const auto hours = seconds / 3600;
    const auto minutes = seconds / 60 % 60;
    const auto rest = seconds % 60;
    if (hours > 0) {
        std::snprintf(buffer.data(), buffer.size(), "%llu:%02llu:%02llu",
                      static_cast<unsigned long long>(hours), static_cast<unsigned long long>(minutes),
                      static_cast<unsigned long long>(rest));
    } else {
        std::snprintf(buffer.data(), buffer.size(), "%llu:%02llu", static_cast<unsigned long long>(minutes),
                      static_cast<unsigned long long>(rest));
    }
    return buffer.data();
}

std::string Text::grouped(std::uint64_t value) {
    const std::string digits = std::to_string(value);
    const char separator = Texts::get().german ? ' ' : ',';
    std::string out;
    for (std::size_t i = 0; i < digits.size(); ++i) {
        if (i > 0 && (digits.size() - i) % 3 == 0) {
            out.push_back(separator);
        }
        out.push_back(digits[i]);
    }
    return out;
}

}