#pragma once

#include <chrono>
#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>

#include "bar.h"

namespace kd::cli {

enum class ProgressUnit { Count, Bytes };

class Progress {
public:
    /// Starts a progress line `label  ████░░░  60 % · 10/16`. With `ProgressUnit::Bytes` the
    /// detail shows size, speed and remaining time. A total of 0 draws a bouncing bar with the
    /// elapsed time. On a terminal the line is redrawn every 100 ms, without one only the final
    /// line is printed.
    Progress(std::string label, std::uint64_t total, ProgressUnit unit = ProgressUnit::Count, BarStyle style = BarStyle::Block);

    /// Stops the redraw and removes the line if the progress did not end.
    ~Progress();

    Progress(const Progress&) = delete;
    Progress& operator=(const Progress&) = delete;

    /// Adds `amount` to the current value.
    void advance(std::uint64_t amount = 1);

    /// Sets the current value.
    void set(std::uint64_t value);

    /// Ends with `✔ text (seconds)`. An empty text keeps the label.
    void finish(std::string_view text = {});

    /// Ends with `✖ text`. An empty text keeps the label.
    void fail(std::string_view text = {});

private:
    std::string line(std::size_t tick);
    void end(bool ok, std::string_view text);
    void stop();

    std::mutex mutex_;
    std::string label_;
    std::uint64_t total_;
    std::uint64_t value_ = 0;
    ProgressUnit unit_;
    BarStyle style_;
    std::chrono::steady_clock::time_point started_;
    bool terminal_;
    bool running_ = true;
    std::jthread thread_;
};

}