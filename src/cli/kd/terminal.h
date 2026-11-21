#pragma once

#include <cstdio>
#include <string>
#include <string_view>

namespace kd::cli {

enum class ColorMode { Auto, Always, Never };

enum class KeyType { Char, Up, Down, Left, Right, Home, End, Enter, Escape, Backspace, Delete, Tab, Space, Interrupt, Unknown };

struct Key {
    KeyType type = KeyType::Unknown;
    std::string text;
};

class Terminal {
public:
    /// Sets the color mode: `Auto` colors only a terminal without NO_COLOR, `Always` and `Never` force it.
    static void setColorMode(ColorMode mode);

    /// Parses `auto`, `always` or `never` (e.g. from `--color`) and sets the mode. Returns false for
    /// other values.
    static bool setColorMode(std::string_view mode);

    /// True when output on stdout is colored.
    static bool colors();

    /// True when stdin and stdout are terminals.
    static bool interactive();

    /// True when the stream is a terminal.
    static bool isTerminal(std::FILE* stream);

    /// Columns of the terminal: from the console, then COLUMNS, otherwise 80.
    static std::size_t width();

    /// Writes text to stdout and flushes it. On Windows the console is switched to UTF-8 and
    /// ANSI sequences on first use.
    static void write(std::string_view text);

    /// Writes text to stderr and flushes it.
    static void writeError(std::string_view text);

    /// Hides the cursor and installs a SIGINT handler that shows it again before the program ends.
    static void hideCursor();

    /// Shows the cursor.
    static void showCursor();

    /// Reads one key while a `RawMode` is active. Arrow, Home, End and Delete sequences become
    /// their key type, Ctrl+C becomes `Interrupt`, printable input is returned as UTF-8 text.
    static Key readKey();

private:
    static void prepare();
};

class RawMode {
public:
    /// Switches stdin to unbuffered input without echo and signals. Restores it on destruction.
    RawMode();
    ~RawMode();
    RawMode(const RawMode&) = delete;
    RawMode& operator=(const RawMode&) = delete;

private:
    bool active_ = false;
#ifdef _WIN32
    unsigned long mode_ = 0;
#else
    unsigned char state_[128]{};
#endif
};

}