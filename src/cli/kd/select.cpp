#include "select.h"

#include <numeric>

#include "style.h"
#include "terminal.h"
#include "texts.h"

namespace kd::cli {

Select::Select(std::string question, std::vector<Choice> choices) : ChoicePrompt(std::move(question), std::move(choices)) {}

Select& Select::initial(std::size_t index) {
    initial_ = index;
    return *this;
}

std::expected<std::size_t, PromptError> Select::run() {
    if (const auto error = begin()) {
        return std::unexpected(*error);
    }
    if (choices_.empty()) {
        return std::unexpected(abort());
    }
    std::vector<std::size_t> all(choices_.size());
    std::iota(all.begin(), all.end(), 0);
    std::size_t cursor = std::min(initial_, choices_.size() - 1);

    RawMode raw;
    while (true) {
        std::vector<std::string> lines{questionLine()};
        const auto list = rows(
            all, cursor, [](std::size_t, bool) { return std::string(); },
            [this](std::size_t index, bool current) {
                return current ? Style::paint(choices_[index].label, Theme::accent, true)
                               : Style::paint(choices_[index].label, Theme::text);
            });
        lines.insert(lines.end(), list.begin(), list.end());
        lines.push_back("");
        lines.push_back(hintLine(Texts::get().selectHint));
        draw(lines);

        switch (Terminal::readKey().type) {
        case KeyType::Interrupt:
        case KeyType::Escape:
            return std::unexpected(abort());
        case KeyType::Up:
            cursor = cursor == 0 ? choices_.size() - 1 : cursor - 1;
            break;
        case KeyType::Down:
            cursor = cursor + 1 == choices_.size() ? 0 : cursor + 1;
            break;
        case KeyType::Home:
            cursor = 0;
            break;
        case KeyType::End:
            cursor = choices_.size() - 1;
            break;
        case KeyType::Enter:
            succeed(choices_[cursor].label);
            return cursor;
        default:
            break;
        }
    }
}

}