#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "prompt.h"

namespace kd::cli {

struct Choice {
    std::string label;
    std::string hint;
};

class ChoicePrompt : public Prompt {
public:
    ChoicePrompt(std::string question, std::vector<Choice> choices);

    /// Number of rows shown at once, the list scrolls around the cursor.
    ChoicePrompt& pageSize(std::size_t size);

protected:
    /// Rows for the choices in `visible` (indices into the choices) with the cursor at
    /// `cursor` (index into `visible`): `❯` marker, optional mark from `mark`, label padded to the
    /// longest label, hint muted. Hidden rows above and below are counted as `↑ n weitere` and
    /// `↓ n weitere`. `label` formats the label of a row.
    template <typename Mark, typename Label>
    std::vector<std::string> rows(const std::vector<std::size_t>& visible, std::size_t cursor, Mark mark, Label label) const;

    std::vector<Choice> choices_;
    std::size_t pageSize_ = 7;
    std::size_t labelWidth_ = 0;

private:
    std::string row(bool current, const std::string& mark, const std::string& label, const Choice& choice) const;
    std::string more(std::string_view arrow, std::size_t count) const;
};

template <typename Mark, typename Label>
std::vector<std::string> ChoicePrompt::rows(const std::vector<std::size_t>& visible, std::size_t cursor, Mark mark,
                                            Label label) const {
    std::vector<std::string> lines;
    const std::size_t count = visible.size();
    const std::size_t page = std::min(pageSize_, count);
    std::size_t top = cursor > page / 2 ? cursor - page / 2 : 0;
    top = std::min(top, count - page);
    if (top > 0) {
        lines.push_back(more("↑", top));
    }
    for (std::size_t i = top; i < top + page; ++i) {
        const std::size_t index = visible[i];
        lines.push_back(row(i == cursor, mark(index, i == cursor), label(index, i == cursor), choices_[index]));
    }
    if (top + page < count) {
        lines.push_back(more("↓", count - top - page));
    }
    return lines;
}

}