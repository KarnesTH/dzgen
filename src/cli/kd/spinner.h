#pragma once

#include <chrono>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>

namespace kd::cli {

class Spinner {
public:
    /// Starts a spinner line `⠋ text` that animates every 80 ms on a terminal. Without a
    /// terminal nothing is shown until the spinner ends.
    explicit Spinner(std::string text);

    /// Stops the animation and removes the line if the spinner did not end.
    ~Spinner();

    Spinner(const Spinner&) = delete;
    Spinner& operator=(const Spinner&) = delete;

    /// Replaces the text of the running line.
    void setText(std::string text);

    /// Ends with the success mark and `text (seconds)`. An empty text keeps the spinner text.
    void succeed(std::string_view text = {});

    /// Ends with the error mark and `text (seconds)`. An empty text keeps the spinner text.
    void fail(std::string_view text = {});

private:
    void finish(bool ok, std::string_view text);
    void stop();

    std::mutex mutex_;
    std::string text_;
    std::chrono::steady_clock::time_point started_;
    bool terminal_;
    bool running_ = true;
    std::jthread thread_;
};

}