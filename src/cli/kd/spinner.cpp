#include "spinner.h"

#include <array>

#include "style.h"
#include "terminal.h"
#include "text.h"

namespace kd::cli {

namespace {

constexpr std::array<std::string_view, 10> Frames{"⠋", "⠙", "⠹", "⠸", "⠼", "⠴", "⠦", "⠧", "⠇", "⠏"};
constexpr auto FrameTime = std::chrono::milliseconds(80);

}

Spinner::Spinner(std::string text)
    : text_(std::move(text)), started_(std::chrono::steady_clock::now()), terminal_(Terminal::isTerminal(stdout)) {
    if (!terminal_) {
        return;
    }
    Terminal::hideCursor();
    thread_ = std::jthread([this](std::stop_token stop) {
        for (std::size_t frame = 0; !stop.stop_requested(); ++frame) {
            {
                std::lock_guard lock(mutex_);
                const std::string line = Style::paint(Frames[frame % Frames.size()], Theme::accent) + " " + Style::paint(text_, Theme::text);
                Terminal::write("\r\033[2K" + Text::truncate(line, Terminal::width() - 1));
            }
            std::this_thread::sleep_for(FrameTime);
        }
    });
}

Spinner::~Spinner() {
    if (running_) {
        stop();
        if (terminal_) {
            Terminal::write("\r\033[2K");
        }
    }
    Terminal::showCursor();
}

void Spinner::setText(std::string text) {
    std::lock_guard lock(mutex_);
    text_ = std::move(text);
}

void Spinner::succeed(std::string_view text) {
    finish(true, text);
}

void Spinner::fail(std::string_view text) {
    finish(false, text);
}

void Spinner::finish(bool ok, std::string_view text) {
    if (!running_) {
        return;
    }
    stop();
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started_).count();
    std::string line = terminal_ ? "\r\033[2K" : "";
    if (Terminal::colors()) {
        line += ok ? Style::paint("✔", Theme::success) : Style::paint("✖", Theme::error);
    } else {
        line += ok ? "[ok]" : "[error]";
    }
    line += " " + Style::paint(text.empty() ? std::string_view(text_) : text, Theme::text) + " " +
            Style::paint("(" + Text::decimal(seconds) + " s)", Theme::muted) + "\n";
    Terminal::write(line);
    Terminal::showCursor();
}

void Spinner::stop() {
    running_ = false;
    if (thread_.joinable()) {
        thread_.request_stop();
        thread_.join();
    }
}

}