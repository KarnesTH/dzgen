#pragma once

#include <span>
#include <string>
#include <string_view>
#include <utility>

#include "theme.h"

namespace kd::cli {

class Output {
public:
    /// Prints the logo lines in bold accent and the subtitle muted below.
    static void banner(std::span<const std::string_view> logo, std::string_view subtitle = {});

    /// Prints `━━ title (detail) ━━━…` across the terminal width (at most 72 columns).
    static void section(std::string_view title, std::string_view detail = {});

    /// Prints `✔ text detail` with a green mark. Without colors: `[ok] text detail`.
    static void success(std::string_view text, std::string_view detail = {});

    /// Prints `✖ text detail` with a red mark to stderr. Without colors: `[error] text detail`.
    static void error(std::string_view text, std::string_view detail = {});

    /// Prints `⚠ text detail` with a yellow mark. Without colors: `[warn] text detail`.
    static void warn(std::string_view text, std::string_view detail = {});

    /// Prints `ℹ text detail` with an accent mark. Without colors: `[info] text detail`.
    static void info(std::string_view text, std::string_view detail = {});

    /// Prints `● text detail` with an accent dot. Without colors: `[note] text detail`.
    static void note(std::string_view text, std::string_view detail = {});

    /// Prints `· text` muted.
    static void muted(std::string_view text);

    /// Prints one `key value` line per row with the keys muted and padded to the longest key.
    static void keyValue(std::span<const std::pair<std::string, std::string>> rows);

private:
    static std::string status(std::string_view mark, std::string_view plain, const Rgb& color,
                              std::string_view text, std::string_view detail);
};

}