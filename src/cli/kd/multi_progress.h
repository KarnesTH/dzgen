#pragma once

#include <chrono>
#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "bar.h"
#include "progress.h"

namespace kd::cli {

class MultiProgress {
public:
    /// Starts a block with a section line `━━ title (n von m fertig)`, one row per task and,
    /// with `showTotal`, a total row. On a terminal the block is redrawn every 100 ms, without
    /// one each task prints a line when it ends and `done()` prints the total.
    explicit MultiProgress(std::string title, ProgressUnit unit = ProgressUnit::Count, bool showTotal = true);

    /// Stops the redraw.
    ~MultiProgress();

    MultiProgress(const MultiProgress&) = delete;
    MultiProgress& operator=(const MultiProgress&) = delete;

    /// Adds a running task and returns its index.
    std::size_t add(std::string name, std::uint64_t total);

    /// Adds `amount` to the value of the task.
    void advance(std::size_t task, std::uint64_t amount = 1);

    /// Marks the task as finished and fills its bar.
    void finish(std::size_t task);

    /// Marks the task as failed with a short reason shown in its row.
    void fail(std::size_t task, std::string reason);

    /// Draws the block a last time and ends it.
    void done();

private:
    enum class State { Running, Finished, Failed };

    struct Task {
        std::string name;
        std::uint64_t total;
        std::uint64_t value = 0;
        State state = State::Running;
        std::string reason;
        std::chrono::steady_clock::time_point started;
    };

    std::vector<std::string> lines(std::size_t tick) const;
    std::string row(const Task& task, std::size_t tick, std::size_t nameWidth) const;
    std::string amount(std::uint64_t value) const;
    void redraw(std::size_t tick);
    void plain(const Task& task) const;

    mutable std::mutex mutex_;
    std::string title_;
    ProgressUnit unit_;
    bool showTotal_;
    std::vector<Task> tasks_;
    std::size_t drawn_ = 0;
    bool terminal_;
    bool running_ = true;
    std::jthread thread_;
};

}