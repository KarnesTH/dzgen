#pragma once

#include <expected>
#include <string>

#include "prompt.h"

namespace kd::cli {

class Confirm : public Prompt {
public:
    /// Creates a yes/no question. The default is used on Enter and shown as capital letter in
    /// `(j/N)` or `(J/n)`.
    explicit Confirm(std::string question, bool defaultValue = false);

    /// Waits for `j`/`y`, `n` or Enter. Esc and Ctrl+C abort.
    std::expected<bool, PromptError> ask();

private:
    bool default_;
};

}