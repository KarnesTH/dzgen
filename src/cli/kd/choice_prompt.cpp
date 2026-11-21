#include "choice_prompt.h"

#include <algorithm>

#include "style.h"
#include "text.h"
#include "texts.h"

namespace kd::cli {

ChoicePrompt::ChoicePrompt(std::string question, std::vector<Choice> choices)
    : Prompt(std::move(question)), choices_(std::move(choices)) {
    for (const auto& choice : choices_) {
        labelWidth_ = std::max(labelWidth_, Text::width(choice.label));
    }
}

ChoicePrompt& ChoicePrompt::pageSize(std::size_t size) {
    pageSize_ = std::max<std::size_t>(size, 1);
    return *this;
}

std::string ChoicePrompt::row(bool current, const std::string& mark, const std::string& label, const Choice& choice) const {
    std::string line = current ? Style::paint("❯", Theme::accent) + " " : "  ";
    if (!mark.empty()) {
        line += mark + " ";
    }
    const std::size_t fill = labelWidth_ - std::min(labelWidth_, Text::width(choice.label));
    line += label + std::string(fill, ' ');
    if (!choice.hint.empty()) {
        line += "   " + Style::paint(choice.hint, Theme::muted);
    }
    return line;
}

std::string ChoicePrompt::more(std::string_view arrow, std::size_t count) const {
    return "  " + Style::paint(std::string(arrow) + " " + std::to_string(count) + " " + std::string(Texts::get().more), Theme::muted);
}

}