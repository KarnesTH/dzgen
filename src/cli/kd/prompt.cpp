#include "prompt.h"

#include "output.h"
#include "style.h"
#include "terminal.h"
#include "text.h"
#include "texts.h"

namespace kd::cli {

Prompt::Prompt(std::string question) : question_(std::move(question)) {}

Prompt::~Prompt() {
    Terminal::showCursor();
}

std::optional<PromptError> Prompt::begin() {
    if (!Terminal::interactive()) {
        Output::error(Texts::get().notInteractive, question_);
        return PromptError::NotInteractive;
    }
    Terminal::hideCursor();
    return std::nullopt;
}

void Prompt::draw(const std::vector<std::string>& lines) {
    clear();
    const std::size_t width = Terminal::width() - 1;
    std::string out;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (i > 0) {
            out += "\n";
        }
        out += Text::truncate(lines[i], width);
    }
    Terminal::write(out);
    drawn_ = lines.size();
}

void Prompt::succeed(std::string_view answer) {
    clear();
    Terminal::write(Style::mark(Mark::Success) + " " + Style::paint(question_, Theme::text, true) + " " +
                    Style::paint(answer, Theme::accent) + "\n");
    Terminal::showCursor();
}

PromptError Prompt::abort() {
    clear();
    Output::warn(Texts::get().aborted);
    Terminal::showCursor();
    return PromptError::Aborted;
}

std::string Prompt::questionLine(std::string_view suffix) const {
    std::string line = Style::paint("›", Theme::accent, true) + " " + Style::paint(question_, Theme::text, true);
    if (!suffix.empty()) {
        line += " " + Style::paint(suffix, Theme::muted);
    }
    return line;
}

std::string Prompt::inputLine(std::string_view value) {
    return Style::paint("❯", Theme::accent) + " " + Style::paint(value, Theme::text) + Style::inverse(" ");
}

std::string Prompt::hintLine(std::string_view hint) {
    return Style::paint(hint, Theme::muted);
}

std::string Prompt::errorLine(std::string_view message) {
    return Style::mark(Mark::Error) + " " + Style::paint(message, Theme::error);
}

void Prompt::clear() {
    if (drawn_ == 0) {
        return;
    }
    std::string out = "\r\033[2K";
    for (std::size_t i = 1; i < drawn_; ++i) {
        out += "\033[A\033[2K";
    }
    Terminal::write(out);
    drawn_ = 0;
}

}