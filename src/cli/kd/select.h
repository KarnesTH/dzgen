#pragma once

#include <expected>
#include <string>
#include <vector>

#include "choice_prompt.h"

namespace kd::cli {

class Select : public ChoicePrompt {
public:
    Select(std::string question, std::vector<Choice> choices);

    /// Index the cursor starts on.
    Select& initial(std::size_t index);

    /// Moves the cursor with Up/Down (Home/End jump to the ends) and returns the chosen index on Enter.
    std::expected<std::size_t, PromptError> run();

private:
    std::size_t initial_ = 0;
};

}