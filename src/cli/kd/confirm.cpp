#include "confirm.h"

#include <cctype>

#include "style.h"
#include "terminal.h"
#include "texts.h"

namespace kd::cli {

Confirm::Confirm(std::string question, bool defaultValue) : Prompt(std::move(question)), default_(defaultValue) {}

std::expected<bool, PromptError> Confirm::ask() {
    if (const auto error = begin()) {
        return std::unexpected(*error);
    }
    const auto& texts = Texts::get();
    const char yes = texts.yesKey;
    std::string suffix = "(";
    suffix += default_ ? static_cast<char>(std::toupper(yes)) : yes;
    suffix += default_ ? "/n)" : "/N)";

    RawMode raw;
    while (true) {
        draw({questionLine(suffix) + " " + Style::inverse(" ")});
        const Key key = Terminal::readKey();
        bool answer = default_;
        switch (key.type) {
        case KeyType::Interrupt:
        case KeyType::Escape:
            return std::unexpected(abort());
        case KeyType::Enter:
            break;
        case KeyType::Char: {
            const char c = static_cast<char>(std::tolower(static_cast<unsigned char>(key.text[0])));
            if (c == yes) {
                answer = true;
            } else if (c == 'n') {
                answer = false;
            } else {
                continue;
            }
            break;
        }
        default:
            continue;
        }
        succeed(answer ? texts.yes : texts.no);
        return answer;
    }
}

}