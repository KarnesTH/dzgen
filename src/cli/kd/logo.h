#pragma once

#include <array>
#include <string_view>

namespace kd::cli {

struct Logo {
    static constexpr std::array<std::string_view, 5> lines{
        "████   █████   ████  █████  █   █",
        "█   █     █   █      █      ██  █",
        "█   █    █    █  ██  ████   █ █ █",
        "█   █   █     █   █  █      █  ██",
        "████   █████   ████  █████  █   █",
    };
};

}