#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace kd::cli {

enum class PromptError { Aborted, NotInteractive };

class Prompt {
public:
    explicit Prompt(std::string question);
    virtual ~Prompt();
    Prompt(const Prompt&) = delete;
    Prompt& operator=(const Prompt&) = delete;

protected:
    /// Checks for an interactive terminal and hides the cursor. Without a terminal the error is
    /// printed and returned.
    std::optional<PromptError> begin();

    /// Replaces the previously drawn lines with `lines`. Every line is cut to the terminal width.
    void draw(const std::vector<std::string>& lines);

    /// Removes the drawn lines and prints the success mark, the question and the answer, then shows the cursor.
    void succeed(std::string_view answer);

    /// Removes the drawn lines, prints the warning `Abgebrochen`, shows the cursor and returns `Aborted`.
    PromptError abort();

    /// `? question` with the question bold and an optional muted suffix.
    std::string questionLine(std::string_view suffix = {}) const;

    /// `❯ ` in accent followed by `value` and a block cursor.
    static std::string inputLine(std::string_view value);

    /// Muted hint line.
    static std::string hintLine(std::string_view hint);

    /// Error mark and the message in red.
    static std::string errorLine(std::string_view message);

    std::string question_;

private:
    void clear();

    std::size_t drawn_ = 0;
};

}