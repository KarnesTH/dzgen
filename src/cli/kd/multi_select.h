#pragma once

#include <expected>
#include <string>
#include <vector>

#include "choice_prompt.h"

namespace kd::cli {

class MultiSelect : public ChoicePrompt {
public:
    MultiSelect(std::string question, std::vector<Choice> choices);

    /// Indices that start selected.
    MultiSelect& selected(std::vector<std::size_t> indices);

    /// Space toggles the row under the cursor, `a` toggles all, Enter returns the selected
    /// indices in ascending order (an empty selection is allowed).
    std::expected<std::vector<std::size_t>, PromptError> run();

private:
    std::vector<bool> selected_;
};

}