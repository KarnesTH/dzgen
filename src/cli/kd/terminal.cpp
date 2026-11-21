#include "terminal.h"

#include <atomic>
#include <csignal>
#include <cstdlib>
#include <cstring>

#ifdef _WIN32
#include <conio.h>
#include <io.h>
#include <windows.h>
#else
#include <poll.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#endif

namespace kd::cli {

namespace {

std::atomic<ColorMode> colorMode{ColorMode::Auto};
std::atomic<bool> cursorHidden{false};

constexpr char ShowCursor[] = "\033[?25h";

void restoreCursor(int signal) {
    if (cursorHidden.load()) {
#ifdef _WIN32
        _write(1, ShowCursor, sizeof(ShowCursor) - 1);
#else
        [[maybe_unused]] auto written = ::write(STDOUT_FILENO, ShowCursor, sizeof(ShowCursor) - 1);
#endif
    }
    std::signal(signal, SIG_DFL);
    std::raise(signal);
}

#ifndef _WIN32
int readByte(int timeoutMs) {
    if (timeoutMs >= 0) {
        pollfd fd{STDIN_FILENO, POLLIN, 0};
        if (poll(&fd, 1, timeoutMs) <= 0) {
            return -1;
        }
    }
    unsigned char byte = 0;
    return ::read(STDIN_FILENO, &byte, 1) == 1 ? byte : -1;
}

Key escapeSequence() {
    const int first = readByte(30);
    if (first < 0) {
        return {KeyType::Escape, {}};
    }
    if (first != '[' && first != 'O') {
        return {KeyType::Unknown, {}};
    }
    const int code = readByte(30);
    switch (code) {
    case 'A': return {KeyType::Up, {}};
    case 'B': return {KeyType::Down, {}};
    case 'C': return {KeyType::Right, {}};
    case 'D': return {KeyType::Left, {}};
    case 'H': return {KeyType::Home, {}};
    case 'F': return {KeyType::End, {}};
    default: break;
    }
    if (code >= '0' && code <= '9') {
        int last = readByte(30);
        while (last >= 0 && last != '~') {
            last = readByte(30);
        }
        switch (code) {
        case '1':
        case '7': return {KeyType::Home, {}};
        case '4':
        case '8': return {KeyType::End, {}};
        case '3': return {KeyType::Delete, {}};
        default: break;
        }
    }
    return {KeyType::Unknown, {}};
}
#endif

}

void Terminal::setColorMode(ColorMode mode) {
    colorMode = mode;
}

bool Terminal::setColorMode(std::string_view mode) {
    if (mode == "auto") {
        setColorMode(ColorMode::Auto);
    } else if (mode == "always") {
        setColorMode(ColorMode::Always);
    } else if (mode == "never") {
        setColorMode(ColorMode::Never);
    } else {
        return false;
    }
    return true;
}

bool Terminal::colors() {
    switch (colorMode.load()) {
    case ColorMode::Always: return true;
    case ColorMode::Never: return false;
    case ColorMode::Auto: break;
    }
    const char* noColor = std::getenv("NO_COLOR");
    return isTerminal(stdout) && (noColor == nullptr || *noColor == '\0');
}

bool Terminal::interactive() {
    return isTerminal(stdin) && isTerminal(stdout);
}

bool Terminal::isTerminal(std::FILE* stream) {
#ifdef _WIN32
    return _isatty(_fileno(stream)) != 0;
#else
    return isatty(fileno(stream)) != 0;
#endif
}

std::size_t Terminal::width() {
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info{};
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
        return static_cast<std::size_t>(info.srWindow.Right - info.srWindow.Left + 1);
    }
#else
    winsize size{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col > 0) {
        return size.ws_col;
    }
#endif
    if (const char* columns = std::getenv("COLUMNS")) {
        const long value = std::strtol(columns, nullptr, 10);
        if (value > 0) {
            return static_cast<std::size_t>(value);
        }
    }
    return 80;
}

void Terminal::write(std::string_view text) {
    prepare();
    std::fwrite(text.data(), 1, text.size(), stdout);
    std::fflush(stdout);
}

void Terminal::writeError(std::string_view text) {
    prepare();
    std::fflush(stdout);
    std::fwrite(text.data(), 1, text.size(), stderr);
    std::fflush(stderr);
}

void Terminal::hideCursor() {
    if (!isTerminal(stdout)) {
        return;
    }
    if (!cursorHidden.exchange(true)) {
        std::signal(SIGINT, restoreCursor);
        std::signal(SIGTERM, restoreCursor);
    }
    write("\033[?25l");
}

void Terminal::showCursor() {
    if (cursorHidden.exchange(false)) {
        write(ShowCursor);
    }
}

Key Terminal::readKey() {
#ifdef _WIN32
    const wint_t first = _getwch();
    if (first == 0 || first == 0xE0) {
        switch (_getwch()) {
        case 72: return {KeyType::Up, {}};
        case 80: return {KeyType::Down, {}};
        case 75: return {KeyType::Left, {}};
        case 77: return {KeyType::Right, {}};
        case 71: return {KeyType::Home, {}};
        case 79: return {KeyType::End, {}};
        case 83: return {KeyType::Delete, {}};
        default: return {KeyType::Unknown, {}};
        }
    }
    switch (first) {
    case 3: return {KeyType::Interrupt, {}};
    case 8: return {KeyType::Backspace, {}};
    case 9: return {KeyType::Tab, {}};
    case 13: return {KeyType::Enter, {}};
    case 27: return {KeyType::Escape, {}};
    case 32: return {KeyType::Space, " "};
    default: break;
    }
    if (first < 32) {
        return {KeyType::Unknown, {}};
    }
    char buffer[8]{};
    const wchar_t wide[2]{static_cast<wchar_t>(first), 0};
    const int length = WideCharToMultiByte(CP_UTF8, 0, wide, 1, buffer, sizeof(buffer), nullptr, nullptr);
    return {KeyType::Char, std::string(buffer, length > 0 ? static_cast<std::size_t>(length) : 0)};
#else
    const int byte = readByte(-1);
    switch (byte) {
    case -1: return {KeyType::Escape, {}};
    case 3: return {KeyType::Interrupt, {}};
    case 9: return {KeyType::Tab, {}};
    case 10:
    case 13: return {KeyType::Enter, {}};
    case 27: return escapeSequence();
    case 32: return {KeyType::Space, " "};
    case 8:
    case 127: return {KeyType::Backspace, {}};
    default: break;
    }
    if (byte < 32) {
        return {KeyType::Unknown, {}};
    }
    std::string text(1, static_cast<char>(byte));
    const int continuation = byte >= 0xF0 ? 3 : byte >= 0xE0 ? 2 : byte >= 0xC0 ? 1 : 0;
    for (int i = 0; i < continuation; ++i) {
        const int next = readByte(30);
        if (next < 0) {
            break;
        }
        text.push_back(static_cast<char>(next));
    }
    return {KeyType::Char, text};
#endif
}

void Terminal::prepare() {
#ifdef _WIN32
    static const bool prepared = [] {
        SetConsoleOutputCP(CP_UTF8);
        for (const DWORD handle : {STD_OUTPUT_HANDLE, STD_ERROR_HANDLE}) {
            const HANDLE console = GetStdHandle(handle);
            DWORD mode = 0;
            if (GetConsoleMode(console, &mode)) {
                SetConsoleMode(console, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
            }
        }
        return true;
    }();
    (void)prepared;
#endif
}

RawMode::RawMode() {
#ifdef _WIN32
    const HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(input, &mode)) {
        mode_ = mode;
        active_ = SetConsoleMode(input, mode & ~(ENABLE_PROCESSED_INPUT | ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT)) != 0;
    }
#else
    static_assert(sizeof(termios) <= sizeof(state_));
    termios original{};
    if (tcgetattr(STDIN_FILENO, &original) == 0) {
        std::memcpy(state_, &original, sizeof(original));
        termios raw = original;
        raw.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO | ISIG | IEXTEN);
        raw.c_iflag &= ~static_cast<tcflag_t>(IXON | ICRNL);
        raw.c_cc[VMIN] = 1;
        raw.c_cc[VTIME] = 0;
        active_ = tcsetattr(STDIN_FILENO, TCSANOW, &raw) == 0;
    }
#endif
}

RawMode::~RawMode() {
    if (!active_) {
        return;
    }
#ifdef _WIN32
    SetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), mode_);
#else
    termios original{};
    std::memcpy(&original, state_, sizeof(original));
    tcsetattr(STDIN_FILENO, TCSANOW, &original);
#endif
}

}