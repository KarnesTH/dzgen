#include "multi_select.h"

#include <algorithm>
#include <numeric>

#include "style.h"
#include "terminal.h"
#include "texts.h"

namespace kd::cli {

MultiSelect::MultiSelect(std::string question, std::vector<Choice> choices)
    : ChoicePrompt(std::move(question), std::move(choices)), selected_(choices_.size(), false) {}

MultiSelect& MultiSelect::selected(std::vector<std::size_t> indices) {
    for (const auto index : indices) {
        if (index < selected_.size()) {
            selected_[index] = true;
        }
    }
    return *this;
}

std::expected<std::vector<std::size_t>, PromptError> MultiSelect::run() {
    if (const auto error = begin()) {
        return std::unexpected(*error);
    }
    if (choices_.empty()) {
        return std::unexpected(abort());
    }
    const auto& texts = Texts::get();
    std::vector<std::size_t> all(choices_.size());
    std::iota(all.begin(), all.end(), 0);
    std::size_t cursor = 0;

    RawMode raw;
    while (true) {
        const auto count = static_cast<std::size_t>(std::count(selected_.begin(), selected_.end(), true));
        std::vector<std::string> lines{questionLine("(" + std::to_string(count) + " " + std::string(texts.selected) + ")")};
        const auto list = rows(
            all, cursor,
            [this](std::size_t index, bool) {
                return selected_[index] ? Style::paint("◉", Theme::accent) : Style::paint("◯", Theme::muted);
            },
            [this](std::size_t index, bool current) {
                return current ? Style::paint(choices_[index].label, Theme::accent, true)
                               : Style::paint(choices_[index].label, Theme::text);
            });
        lines.insert(lines.end(), list.begin(), list.end());
        lines.push_back("");
        lines.push_back(hintLine(texts.multiSelectHint));
        draw(lines);

        const Key key = Terminal::readKey();
        switch (key.type) {
        case KeyType::Interrupt:
        case KeyType::Escape:
            return std::unexpected(abort());
        case KeyType::Up:
            cursor = cursor == 0 ? choices_.size() - 1 : cursor - 1;
            break;
        case KeyType::Down:
            cursor = cursor + 1 == choices_.size() ? 0 : cursor + 1;
            break;
        case KeyType::Space:
            selected_[cursor] = !selected_[cursor];
            break;
        case KeyType::Char:
            if (key.text == "a" || key.text == "A") {
                const bool all = std::all_of(selected_.begin(), selected_.end(), [](bool value) { return value; });
                std::fill(selected_.begin(), selected_.end(), !all);
            }
            break;
        case KeyType::Enter: {
            std::vector<std::size_t> result;
            std::string answer;
            for (std::size_t i = 0; i < selected_.size(); ++i) {
                if (selected_[i]) {
                    result.push_back(i);
                    answer += (answer.empty() ? "" : ", ") + choices_[i].label;
                }
            }
            succeed(answer.empty() ? texts.none : answer);
            return result;
        }
        default:
            break;
        }
    }
}

}