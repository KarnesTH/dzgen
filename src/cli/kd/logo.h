#pragma once

#include <array>
#include <string_view>

namespace kd::cli {

struct Logo {
    static constexpr std::string_view style = "rounded";
    static constexpr std::array<std::array<std::string_view, 3>, 5> lines{{
        {"   ╷", "", ""},
        {"╭──┤ ╶──╮", "", " ╭──╮ ╭──╮ ╭──╮"},
        {"│  │ ╭──╯", "", " │  │ ├──╯ │  │"},
        {"╰──╯ ╰──╴", "", " ╰──┤ ╰──╴ ╵  ╵"},
        {"", "", "          ╶──╯"},
    }};
};

}