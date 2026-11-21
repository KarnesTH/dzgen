#include "input.h"

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <filesystem>
#include <utility>
#include <vector>

#include "terminal.h"
#include "text.h"
#include "texts.h"

namespace kd::cli {

namespace {

constexpr std::size_t MaxCandidates = 6;

void popCodePoint(std::string& buffer) {
    while (!buffer.empty()) {
        const auto byte = static_cast<unsigned char>(buffer.back());
        buffer.pop_back();
        if ((byte & 0xC0) != 0x80) {
            break;
        }
    }
}

std::optional<long long> parseNumber(std::string_view value) {
    long long number = 0;
    const auto* end = value.data() + value.size();
    const auto [pointer, error] = std::from_chars(value.data(), end, number);
    if (error != std::errc{} || pointer != end) {
        return std::nullopt;
    }
    return number;
}

std::string home() {
#ifdef _WIN32
    const char* value = std::getenv("USERPROFILE");
#else
    const char* value = std::getenv("HOME");
#endif
    return value != nullptr ? value : "";
}

bool isSeparator(char c) {
#ifdef _WIN32
    return c == '/' || c == '\\';
#else
    return c == '/';
#endif
}

}

Input::Input(std::string question) : Prompt(std::move(question)) {}

Input& Input::defaultValue(std::string value) {
    default_ = std::move(value);
    return *this;
}

Input& Input::validator(Validator validator) {
    validator_ = std::move(validator);
    return *this;
}

std::expected<std::string, PromptError> Input::text() {
    return read(Mode::Text);
}

std::expected<std::string, PromptError> Input::password(bool confirm) {
    const std::string question = question_;
    while (true) {
        question_ = question;
        auto first = read(Mode::Password);
        if (!first || !confirm) {
            return first;
        }
        question_ = std::string(Texts::get().confirmPassword);
        auto second = read(Mode::Password);
        question_ = question;
        if (!second) {
            return second;
        }
        if (*first == *second) {
            return first;
        }
        pendingError_ = std::string(Texts::get().passwordMismatch);
    }
}

std::expected<long long, PromptError> Input::number(long long min, long long max) {
    auto value = read(Mode::Number, min, max);
    if (!value) {
        return std::unexpected(value.error());
    }
    return *parseNumber(*value);
}

std::expected<std::string, PromptError> Input::path(bool directoriesOnly) {
    auto value = read(Mode::Path, 0, 0, directoriesOnly);
    if (value && value->starts_with("~")) {
        value->replace(0, 1, home());
    }
    return value;
}

std::expected<std::string, PromptError> Input::read(Mode mode, long long min, long long max, bool directoriesOnly) {
    if (const auto error = begin()) {
        return std::unexpected(*error);
    }
    const auto& texts = Texts::get();
    std::string suffix;
    if (mode == Mode::Number) {
        suffix = "(" + std::to_string(min) + " " + std::string(texts.rangeTo) + " " + std::to_string(max);
        if (!default_.empty()) {
            suffix += ", " + std::string(texts.standard) + " " + default_;
        }
        suffix += ")";
    } else if (!default_.empty() && mode != Mode::Password) {
        suffix = "(" + default_ + ")";
    }

    std::string buffer;
    std::string error = std::exchange(pendingError_, {});
    std::string candidates;
    RawMode raw;
    while (true) {
        std::vector<std::string> lines{questionLine(suffix)};
        std::string shown = buffer;
        if (mode == Mode::Password) {
            shown = Text::repeat("•", Text::width(buffer));
        }
        lines.push_back(inputLine(shown));
        if (!error.empty()) {
            lines.push_back(errorLine(error));
        }
        if (!candidates.empty()) {
            lines.push_back(hintLine("  " + candidates));
        }
        if (mode == Mode::Number) {
            lines.push_back("");
            lines.push_back(hintLine(texts.numberHint));
        } else if (mode == Mode::Path) {
            lines.push_back("");
            lines.push_back(hintLine(texts.pathHint));
        }
        draw(lines);

        const Key key = Terminal::readKey();
        switch (key.type) {
        case KeyType::Interrupt:
        case KeyType::Escape:
            return std::unexpected(abort());
        case KeyType::Backspace:
            popCodePoint(buffer);
            error.clear();
            break;
        case KeyType::Up:
        case KeyType::Down:
            if (mode == Mode::Number) {
                const long long current = parseNumber(buffer.empty() ? default_ : buffer).value_or(min);
                const long long next = std::clamp(current + (key.type == KeyType::Up ? 1 : -1), min, max);
                buffer = std::to_string(next);
                error.clear();
            }
            break;
        case KeyType::Tab:
            if (mode == Mode::Path) {
                candidates = complete(buffer, directoriesOnly);
            }
            break;
        case KeyType::Space:
        case KeyType::Char:
            if (mode == Mode::Number) {
                const bool digit = key.text.size() == 1 && key.text[0] >= '0' && key.text[0] <= '9';
                const bool sign = key.text == "-" && buffer.empty() && min < 0;
                if (!digit && !sign) {
                    break;
                }
            }
            buffer += key.text;
            error.clear();
            candidates.clear();
            break;
        case KeyType::Enter: {
            const std::string value = buffer.empty() ? default_ : buffer;
            if (const auto problem = check(mode, value, min, max)) {
                error = *problem;
                break;
            }
            succeed(mode == Mode::Password ? Text::repeat("•", 8) : value);
            return value;
        }
        default:
            break;
        }
    }
}

std::optional<std::string> Input::check(Mode mode, std::string_view value, long long min, long long max) const {
    const auto& texts = Texts::get();
    if (value.empty()) {
        return std::string(texts.required);
    }
    if (mode == Mode::Number) {
        const auto number = parseNumber(value);
        if (!number) {
            return std::string(texts.notANumber);
        }
        if (*number < min) {
            return std::string(texts.minimum) + " " + std::to_string(min);
        }
        if (*number > max) {
            return std::string(texts.maximum) + " " + std::to_string(max);
        }
    }
    if (validator_) {
        return validator_(value);
    }
    return std::nullopt;
}

std::string Input::complete(std::string& buffer, bool directoriesOnly) {
    namespace fs = std::filesystem;
    std::string expanded = buffer;
    if (expanded.starts_with("~")) {
        expanded.replace(0, 1, home());
    }
    const auto split = std::find_if(expanded.rbegin(), expanded.rend(), isSeparator).base();
    const std::string directory(expanded.begin(), split);
    const std::string prefix(split, expanded.end());

    std::vector<std::string> matches;
    std::error_code error;
    for (const auto& entry : fs::directory_iterator(directory.empty() ? "." : directory, error)) {
        const std::string name = entry.path().filename().string();
        const bool isDirectory = entry.is_directory(error);
        if (!name.starts_with(prefix) || (directoriesOnly && !isDirectory) || (prefix.empty() && name.starts_with("."))) {
            continue;
        }
        matches.push_back(isDirectory ? name + "/" : name);
    }
    if (matches.empty()) {
        return {};
    }
    std::sort(matches.begin(), matches.end());
    std::string common = matches.front();
    for (const auto& match : matches) {
        std::size_t length = 0;
        while (length < common.size() && length < match.size() && common[length] == match[length]) {
            ++length;
        }
        common.resize(length);
    }
    const std::string typed(buffer.begin(), buffer.end() - static_cast<std::ptrdiff_t>(prefix.size()));
    buffer = typed + common;
    if (matches.size() == 1) {
        return {};
    }
    std::string shown;
    for (std::size_t i = 0; i < matches.size() && i < MaxCandidates; ++i) {
        shown += matches[i] + "   ";
    }
    if (matches.size() > MaxCandidates) {
        shown += "+" + std::to_string(matches.size() - MaxCandidates);
    }
    return shown;
}

}