#include "help_formatter.h"

#include <algorithm>

#include "style.h"
#include "terminal.h"
#include "text.h"
#include "texts.h"

namespace kd::cli {

HelpFormatter::HelpFormatter(std::string name, std::string version, std::string description)
    : name_(std::move(name)), version_(std::move(version)), description_(std::move(description)) {}

HelpFormatter& HelpFormatter::usage(std::string line) {
    usages_.push_back(std::move(line));
    return *this;
}

HelpFormatter& HelpFormatter::command(std::string name, std::string description) {
    commands_.push_back({std::move(name), std::move(description)});
    return *this;
}

HelpFormatter& HelpFormatter::option(std::string flags, std::string description, std::string valueName) {
    if (!valueName.empty()) {
        flags += " " + Style::paint("<" + valueName + ">", Theme::muted);
    }
    options_.push_back({std::move(flags), std::move(description)});
    return *this;
}

std::string HelpFormatter::render() const {
    const auto& texts = Texts::get();
    std::string out = Style::paint(name_, Theme::text, true) + " " + Style::paint(version_, Theme::muted) + "\n";
    if (!description_.empty()) {
        out += Style::paint(description_, Theme::text) + "\n";
    }
    if (!usages_.empty()) {
        out += "\n" + Style::paint(texts.usage, Theme::accent, true) + "\n";
        for (const auto& line : usages_) {
            out += "  " + Style::paint(name_, Theme::text, true) + " " + Style::paint(line, Theme::muted) + "\n";
        }
    }
    out += section(texts.commands, commands_);
    out += section(texts.options, options_);
    return out;
}

void HelpFormatter::print() const {
    Terminal::write(render());
}

std::string HelpFormatter::section(std::string_view title, const std::vector<Entry>& entries) {
    if (entries.empty()) {
        return {};
    }
    std::size_t width = 0;
    for (const auto& entry : entries) {
        width = std::max(width, Text::width(entry.name));
    }
    std::string out = "\n" + Style::paint(title, Theme::accent, true) + "\n";
    for (const auto& entry : entries) {
        out += "  " + Style::paint(Text::pad(entry.name, width), Theme::text, true) + "   " +
               Style::paint(entry.description, Theme::muted) + "\n";
    }
    return out;
}

}