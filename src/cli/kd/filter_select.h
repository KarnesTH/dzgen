#pragma once

#include <expected>
#include <string>
#include <vector>

#include "choice_prompt.h"

namespace kd::cli {

class FilterSelect : public ChoicePrompt {
public:
    FilterSelect(std::string question, std::vector<Choice> choices);

    /// Typing filters the labels (case-insensitive substring, matches highlighted), Up/Down move
    /// the cursor, Enter returns the index of the chosen row in the full list.
    std::expected<std::size_t, PromptError> run();

private:
    std::vector<std::size_t> filter(const std::string& query) const;
    std::string highlight(std::size_t index, const std::string& query, bool current) const;
    static std::string lower(std::string_view text);
};

}