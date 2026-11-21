#pragma once

#include <expected>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

#include "prompt.h"

namespace kd::cli {

class Input : public Prompt {
public:
    /// Returns an error message for an invalid value, `std::nullopt` for a valid one.
    using Validator = std::function<std::optional<std::string>(std::string_view)>;

    explicit Input(std::string question);

    /// Value used when Enter is pressed on an empty line, shown as `(value)` after the question.
    Input& defaultValue(std::string value);

    /// Checks the value on Enter. An error message keeps the prompt open and is shown below it.
    Input& validator(Validator validator);

    /// Reads one line of text. Empty input without default fails with "Eingabe erforderlich".
    std::expected<std::string, PromptError> text();

    /// Reads a line shown as `•`. With `confirm` the password is asked a second time until both match.
    std::expected<std::string, PromptError> password(bool confirm = false);

    /// Reads a whole number in `min` to `max`. Up and Down change the value by one.
    std::expected<long long, PromptError> number(long long min, long long max);

    /// Reads a path. Tab completes file and directory names (only directories with
    /// `directoriesOnly`), `~` stands for the home directory.
    std::expected<std::string, PromptError> path(bool directoriesOnly = false);

private:
    enum class Mode { Text, Password, Number, Path };

    std::expected<std::string, PromptError> read(Mode mode, long long min = 0, long long max = 0,
                                                 bool directoriesOnly = false);
    std::optional<std::string> check(Mode mode, std::string_view value, long long min, long long max) const;
    static std::string complete(std::string& buffer, bool directoriesOnly);

    std::string default_;
    Validator validator_;
    std::string pendingError_;
};

}