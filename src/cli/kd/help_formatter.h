#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace kd::cli {

class HelpFormatter {
public:
    /// Creates the help with program name, version and a one-line description.
    HelpFormatter(std::string name, std::string version, std::string description);

    /// Adds a usage line, e.g. `<command> [options]`, printed after the program name.
    HelpFormatter& usage(std::string line);

    /// Adds a command with its description.
    HelpFormatter& command(std::string name, std::string description);

    /// Adds an option, e.g. `-n, --dry-run`, with an optional value name shown as `<value>`.
    HelpFormatter& option(std::string flags, std::string description, std::string valueName = {});

    /// Builds the help: name and version, description, then the USAGE, COMMANDS and OPTIONS
    /// sections with the descriptions aligned in one column per section.
    std::string render() const;

    /// Writes `render()` to stdout.
    void print() const;

private:
    struct Entry {
        std::string name;
        std::string description;
    };

    static std::string section(std::string_view title, const std::vector<Entry>& entries);

    std::string name_;
    std::string version_;
    std::string description_;
    std::vector<std::string> usages_;
    std::vector<Entry> commands_;
    std::vector<Entry> options_;
};

}