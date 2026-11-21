#include "filter_select.h"

#include <cctype>

#include "style.h"
#include "terminal.h"
#include "texts.h"

namespace kd::cli {

FilterSelect::FilterSelect(std::string question, std::vector<Choice> choices)
    : ChoicePrompt(std::move(question), std::move(choices)) {}

std::expected<std::size_t, PromptError> FilterSelect::run() {
    if (const auto error = begin()) {
        return std::unexpected(*error);
    }
    const auto& texts = Texts::get();
    std::string query;
    std::size_t cursor = 0;

    RawMode raw;
    while (true) {
        const auto visible = filter(query);
        cursor = visible.empty() ? 0 : std::min(cursor, visible.size() - 1);
        const std::string count =
            std::to_string(visible.size()) + " " + std::string(texts.of) + " " + std::to_string(choices_.size());
        std::vector<std::string> lines{questionLine(), inputLine(query) + "   " + Style::paint(count, Theme::muted)};
        if (visible.empty()) {
            lines.push_back("  " + Style::paint(texts.noMatches, Theme::muted));
        } else {
            const auto list = rows(
                visible, cursor, [](std::size_t, bool) { return std::string(); },
                [this, &query](std::size_t index, bool current) { return highlight(index, query, current); });
            lines.insert(lines.end(), list.begin(), list.end());
        }
        lines.push_back("");
        lines.push_back(hintLine(texts.filterHint));
        draw(lines);

        const Key key = Terminal::readKey();
        switch (key.type) {
        case KeyType::Interrupt:
        case KeyType::Escape:
            return std::unexpected(abort());
        case KeyType::Up:
            if (!visible.empty()) {
                cursor = cursor == 0 ? visible.size() - 1 : cursor - 1;
            }
            break;
        case KeyType::Down:
            if (!visible.empty()) {
                cursor = cursor + 1 == visible.size() ? 0 : cursor + 1;
            }
            break;
        case KeyType::Backspace:
            while (!query.empty()) {
                const auto byte = static_cast<unsigned char>(query.back());
                query.pop_back();
                if ((byte & 0xC0) != 0x80) {
                    break;
                }
            }
            cursor = 0;
            break;
        case KeyType::Space:
        case KeyType::Char:
            query += key.text;
            cursor = 0;
            break;
        case KeyType::Enter:
            if (!visible.empty()) {
                succeed(choices_[visible[cursor]].label);
                return visible[cursor];
            }
            break;
        default:
            break;
        }
    }
}

std::vector<std::size_t> FilterSelect::filter(const std::string& query) const {
    const std::string needle = lower(query);
    std::vector<std::size_t> visible;
    for (std::size_t i = 0; i < choices_.size(); ++i) {
        if (lower(choices_[i].label).find(needle) != std::string::npos) {
            visible.push_back(i);
        }
    }
    return visible;
}

std::string FilterSelect::highlight(std::size_t index, const std::string& query, bool current) const {
    const std::string& label = choices_[index].label;
    const Rgb base = current ? Theme::accent : Theme::text;
    const std::size_t start = query.empty() ? std::string::npos : lower(label).find(lower(query));
    if (start == std::string::npos) {
        return Style::paint(label, base, current);
    }
    const std::size_t end = start + query.size();
    return Style::paint(label.substr(0, start), base, current) + Style::paint(label.substr(start, query.size()), Theme::accent, true) +
           Style::paint(label.substr(end), base, current);
}

std::string FilterSelect::lower(std::string_view text) {
    std::string out(text);
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

}