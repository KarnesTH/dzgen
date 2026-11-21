#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace kd::cli {

class Steps {
public:
    /// Creates the steps with their labels, shown as `[n/total] label`.
    explicit Steps(std::vector<std::string> labels);

    /// Marks the step at `index` as running: `❯ [n/total] label` in accent. Without a terminal
    /// nothing is printed until the step ends.
    void start(std::size_t index);

    /// Replaces the running line with `✔ [n/total] label detail`.
    void done(std::string_view detail = {});

    /// Replaces the running line with `✖ [n/total] label detail`.
    void fail(std::string_view detail = {});

private:
    std::string label(std::size_t index) const;
    void finish(bool ok, std::string_view detail);

    std::vector<std::string> labels_;
    std::size_t current_ = 0;
    bool running_ = false;
    std::size_t labelWidth_ = 0;
};

}