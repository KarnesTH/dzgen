#include "steps.h"

#include <algorithm>

#include "style.h"
#include "terminal.h"
#include "text.h"

namespace kd::cli {

Steps::Steps(std::vector<std::string> labels) : labels_(std::move(labels)) {
    for (const auto& label : labels_) {
        labelWidth_ = std::max(labelWidth_, Text::width(label));
    }
}

void Steps::start(std::size_t index) {
    current_ = std::min(index, labels_.size() - 1);
    running_ = true;
    if (Terminal::isTerminal(stdout)) {
        Terminal::write(Style::paint("❯", Theme::accent) + " " + Style::paint(label(current_), Theme::accent, true));
    }
}

void Steps::done(std::string_view detail) {
    finish(true, detail);
}

void Steps::fail(std::string_view detail) {
    finish(false, detail);
}

std::string Steps::label(std::size_t index) const {
    return "[" + std::to_string(index + 1) + "/" + std::to_string(labels_.size()) + "] " + labels_[index];
}

void Steps::finish(bool ok, std::string_view detail) {
    if (!running_) {
        return;
    }
    running_ = false;
    std::string line = Terminal::isTerminal(stdout) ? "\r\033[K" : "";
    if (Terminal::colors()) {
        line += ok ? Style::paint("✔", Theme::success) : Style::paint("✖", Theme::error);
    } else {
        line += ok ? "[ok]" : "[error]";
    }
    const std::string number = "[" + std::to_string(current_ + 1) + "/" + std::to_string(labels_.size()) + "]";
    line += " " + Style::paint(number, Theme::muted) + " " + Style::paint(Text::pad(labels_[current_], labelWidth_), Theme::text);
    if (!detail.empty()) {
        line += "  " + Style::paint(detail, Theme::muted);
    }
    Terminal::write(line + "\n");
}

}