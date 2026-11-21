#include "progress.h"

#include <algorithm>
#include <cmath>

#include "style.h"
#include "terminal.h"
#include "text.h"
#include "texts.h"

namespace kd::cli {

namespace {

constexpr auto TickTime = std::chrono::milliseconds(100);
constexpr std::size_t MaxBar = 40;
constexpr std::size_t MinBar = 10;

}

Progress::Progress(std::string label, std::uint64_t total, ProgressUnit unit, BarStyle style)
    : label_(std::move(label)), total_(total), unit_(unit), style_(style), started_(std::chrono::steady_clock::now()),
      terminal_(Terminal::isTerminal(stdout)) {
    if (!terminal_) {
        return;
    }
    Terminal::hideCursor();
    thread_ = std::jthread([this](std::stop_token stop) {
        for (std::size_t tick = 0; !stop.stop_requested(); ++tick) {
            {
                std::lock_guard lock(mutex_);
                Terminal::write("\r\033[2K" + Text::truncate(line(tick), Terminal::width() - 1));
            }
            std::this_thread::sleep_for(TickTime);
        }
    });
}

Progress::~Progress() {
    if (running_) {
        stop();
        if (terminal_) {
            Terminal::write("\r\033[2K");
        }
    }
    Terminal::showCursor();
}

void Progress::advance(std::uint64_t amount) {
    std::lock_guard lock(mutex_);
    value_ += amount;
}

void Progress::set(std::uint64_t value) {
    std::lock_guard lock(mutex_);
    value_ = value;
}

void Progress::finish(std::string_view text) {
    end(true, text);
}

void Progress::fail(std::string_view text) {
    end(false, text);
}

std::string Progress::line(std::size_t tick) {
    const auto& texts = Texts::get();
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started_).count();
    const std::string head = Style::paint(label_, Theme::text) + "  ";
    std::string tail;
    double fraction = 0.0;
    if (total_ == 0) {
        tail = "  " + Style::paint(Text::duration(static_cast<std::uint64_t>(seconds)), Theme::muted);
    } else {
        fraction = std::min(1.0, static_cast<double>(value_) / static_cast<double>(total_));
        const auto percent = static_cast<int>(std::floor(fraction * 100.0));
        tail = "  " + Style::paint(Text::pad(std::to_string(percent) + " %", 5, Align::Right), Theme::text, true);
        if (unit_ == ProgressUnit::Bytes) {
            tail += Style::paint(" · " + Text::bytes(value_) + " / " + Text::bytes(total_), Theme::muted);
            if (seconds > 0.5 && value_ > 0) {
                const double speed = static_cast<double>(value_) / seconds;
                const auto left = static_cast<std::uint64_t>(static_cast<double>(total_ - std::min(value_, total_)) / speed);
                tail += Style::paint(" · " + Text::bytes(static_cast<std::uint64_t>(speed)) + "/s · " + std::string(texts.remaining) +
                                         " " + Text::duration(left),
                                     Theme::muted);
            }
        } else {
            tail += Style::paint(" · " + Text::grouped(value_) + "/" + Text::grouped(total_), Theme::muted);
        }
    }
    const std::size_t width = Terminal::width() - 1;
    const std::size_t used = Text::width(head) + Text::width(tail) + (style_ == BarStyle::Ascii ? 2 : 0);
    const std::size_t bar = std::clamp(width > used ? width - used : MinBar, MinBar, MaxBar);
    const std::string drawn = total_ == 0 ? Bar::bouncing(tick, bar, style_, Theme::accent) : Bar::filled(fraction, bar, style_, Theme::accent);
    return head + drawn + tail;
}

void Progress::end(bool ok, std::string_view text) {
    if (!running_) {
        return;
    }
    stop();
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started_).count();
    std::string out = terminal_ ? "\r\033[2K" : "";
    if (Terminal::colors()) {
        out += ok ? Style::paint("✔", Theme::success) : Style::paint("✖", Theme::error);
    } else {
        out += ok ? "[ok]" : "[error]";
    }
    out += " " + Style::paint(text.empty() ? std::string_view(label_) : text, Theme::text);
    if (ok) {
        out += " " + Style::paint("(" + Text::decimal(seconds) + " s)", Theme::muted);
    }
    Terminal::write(out + "\n");
    Terminal::showCursor();
}

void Progress::stop() {
    running_ = false;
    if (thread_.joinable()) {
        thread_.request_stop();
        thread_.join();
    }
}

}