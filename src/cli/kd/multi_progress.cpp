#include "multi_progress.h"

#include <algorithm>
#include <array>
#include <cmath>

#include "output.h"
#include "style.h"
#include "terminal.h"
#include "text.h"
#include "texts.h"

namespace kd::cli {

namespace {

constexpr std::array<std::string_view, 10> Frames{"⠋", "⠙", "⠹", "⠸", "⠼", "⠴", "⠦", "⠧", "⠇", "⠏"};
constexpr auto TickTime = std::chrono::milliseconds(100);
constexpr std::size_t BarWidth = 20;
constexpr std::size_t SectionWidth = 72;

}

MultiProgress::MultiProgress(std::string title, ProgressUnit unit, bool showTotal)
    : title_(std::move(title)), unit_(unit), showTotal_(showTotal), terminal_(Terminal::isTerminal(stdout)) {
    if (!terminal_) {
        Output::section(title_);
        return;
    }
    Terminal::hideCursor();
    thread_ = std::jthread([this](std::stop_token stop) {
        for (std::size_t tick = 0; !stop.stop_requested(); ++tick) {
            redraw(tick);
            std::this_thread::sleep_for(TickTime);
        }
    });
}

MultiProgress::~MultiProgress() {
    done();
}

std::size_t MultiProgress::add(std::string name, std::uint64_t total) {
    std::lock_guard lock(mutex_);
    tasks_.push_back({std::move(name), total, 0, State::Running, {}, std::chrono::steady_clock::now()});
    return tasks_.size() - 1;
}

void MultiProgress::advance(std::size_t task, std::uint64_t amount) {
    std::lock_guard lock(mutex_);
    if (task < tasks_.size()) {
        tasks_[task].value += amount;
    }
}

void MultiProgress::finish(std::size_t task) {
    std::lock_guard lock(mutex_);
    if (task < tasks_.size() && tasks_[task].state == State::Running) {
        tasks_[task].state = State::Finished;
        tasks_[task].value = std::max(tasks_[task].value, tasks_[task].total);
        if (!terminal_) {
            plain(tasks_[task]);
        }
    }
}

void MultiProgress::fail(std::size_t task, std::string reason) {
    std::lock_guard lock(mutex_);
    if (task < tasks_.size() && tasks_[task].state == State::Running) {
        tasks_[task].state = State::Failed;
        tasks_[task].reason = std::move(reason);
        if (!terminal_) {
            plain(tasks_[task]);
        }
    }
}

void MultiProgress::done() {
    if (!running_) {
        return;
    }
    running_ = false;
    if (thread_.joinable()) {
        thread_.request_stop();
        thread_.join();
    }
    if (terminal_) {
        redraw(0);
        Terminal::write("\n");
        Terminal::showCursor();
        return;
    }
    std::lock_guard lock(mutex_);
    if (showTotal_ && !tasks_.empty()) {
        const auto all = lines(0);
        Terminal::write(Text::truncate(all.back(), Terminal::width() - 1) + "\n");
    }
}

std::vector<std::string> MultiProgress::lines(std::size_t tick) const {
    const auto& texts = Texts::get();
    const auto finished = static_cast<std::size_t>(
        std::count_if(tasks_.begin(), tasks_.end(), [](const Task& task) { return task.state == State::Finished; }));
    const std::size_t width = std::min(Terminal::width(), SectionWidth);
    const std::string head = Style::paint("━━", Theme::accent) + " " + Style::paint(title_, Theme::text, true) + " " +
                             Style::paint("(" + std::to_string(finished) + " " + std::string(texts.of) + " " +
                                              std::to_string(tasks_.size()) + ")",
                                          Theme::muted);
    const std::size_t used = Text::width(head) + 1;
    std::vector<std::string> out{head + " " + Style::paint(Text::repeat("━", width > used + 2 ? width - used : 2), Theme::accent)};

    std::size_t nameWidth = Text::width(texts.total);
    for (const auto& task : tasks_) {
        nameWidth = std::max(nameWidth, Text::width(task.name));
    }
    nameWidth = std::min<std::size_t>(nameWidth, 28);
    std::uint64_t value = 0;
    std::uint64_t total = 0;
    for (const auto& task : tasks_) {
        out.push_back(row(task, tick, nameWidth));
        value += std::min(task.value, task.total);
        total += task.total;
    }
    if (showTotal_ && !tasks_.empty()) {
        out.push_back(Style::paint(Text::repeat("─", std::min(Terminal::width() - 1, SectionWidth)), Theme::faint));
        const double fraction = total == 0 ? 1.0 : static_cast<double>(value) / static_cast<double>(total);
        const auto percent = static_cast<int>(std::floor(fraction * 100.0));
        out.push_back("  " + Style::paint(Text::pad(texts.total, nameWidth), Theme::text, true) + "  " +
                      Bar::filled(fraction, BarWidth, BarStyle::Block, Theme::accent) + "  " +
                      Style::paint(Text::pad(std::to_string(percent) + " %", 5, Align::Right), Theme::text, true) + "  " +
                      Style::paint(amount(value) + " / " + amount(total), Theme::muted));
    }
    return out;
}

std::string MultiProgress::row(const Task& task, std::size_t tick, std::size_t nameWidth) const {
    const auto& texts = Texts::get();
    const double fraction = task.total == 0 ? 1.0 : std::min(1.0, static_cast<double>(task.value) / static_cast<double>(task.total));
    const auto percent = static_cast<int>(std::floor(fraction * 100.0));
    std::string mark;
    Rgb color = Theme::accent;
    switch (task.state) {
    case State::Running: mark = Style::paint(Frames[tick % Frames.size()], Theme::accent); break;
    case State::Finished:
        mark = Style::paint("✔", Theme::success);
        color = Theme::success;
        break;
    case State::Failed:
        mark = Style::paint("✖", Theme::error);
        color = Theme::error;
        break;
    }
    std::string line = mark + " " + Style::paint(Text::pad(task.name, nameWidth), Theme::text) + "  " +
                       Bar::filled(fraction, BarWidth, BarStyle::Block, color) + "  ";
    if (task.state == State::Failed) {
        return line + Style::paint(Text::pad(texts.failed, 7, Align::Right), Theme::error) + "  " + Style::paint(task.reason, Theme::muted);
    }
    line += Style::paint(Text::pad(std::to_string(percent) + " %", 5, Align::Right), Theme::text) + "  ";
    if (task.state == State::Running && unit_ == ProgressUnit::Bytes) {
        const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - task.started).count();
        if (seconds > 0.5 && task.value > 0) {
            const double speed = static_cast<double>(task.value) / seconds;
            const auto left = static_cast<std::uint64_t>(static_cast<double>(task.total - std::min(task.value, task.total)) / speed);
            return line + Style::paint(Text::bytes(static_cast<std::uint64_t>(speed)) + "/s · " + Text::duration(left), Theme::muted);
        }
        return line;
    }
    return line + Style::paint(amount(task.state == State::Finished ? task.total : task.value), Theme::muted);
}

std::string MultiProgress::amount(std::uint64_t value) const {
    return unit_ == ProgressUnit::Bytes ? Text::bytes(value) : Text::grouped(value);
}

void MultiProgress::redraw(std::size_t tick) {
    std::lock_guard lock(mutex_);
    std::string out = "\r\033[2K";
    for (std::size_t i = 1; i < drawn_; ++i) {
        out += "\033[A\033[2K";
    }
    const auto all = lines(tick);
    const std::size_t width = Terminal::width() - 1;
    for (std::size_t i = 0; i < all.size(); ++i) {
        out += (i > 0 ? "\n" : "") + Text::truncate(all[i], width);
    }
    Terminal::write(out);
    drawn_ = all.size();
}

void MultiProgress::plain(const Task& task) const {
    std::string line = Terminal::colors() ? (task.state == State::Finished ? Style::paint("✔", Theme::success) : Style::paint("✖", Theme::error))
                                          : (task.state == State::Finished ? "[ok]" : "[error]");
    line += " " + Style::paint(task.name, Theme::text) + " " +
            Style::paint(task.state == State::Finished ? amount(task.total) : task.reason, Theme::muted);
    Terminal::write(line + "\n");
}

}