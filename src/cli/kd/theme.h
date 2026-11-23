#pragma once

#include <cstdint>

namespace kd::cli {

struct Rgb {
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
};

struct Theme {
    static constexpr Rgb accent{0xb2, 0x10, 0xf2};
    static constexpr Rgb text{0xf0, 0xec, 0xf5};
    static constexpr Rgb secondary{0xc5, 0xbf, 0xd4};
    static constexpr Rgb muted{0x8c, 0x86, 0x9c};
    static constexpr Rgb faint{0x5e, 0x59, 0x6e};
    static constexpr Rgb success{0x6f, 0xd6, 0xa1};
    static constexpr Rgb warning{0xf0, 0xb1, 0x50};
    static constexpr Rgb error{0xff, 0x7a, 0x8a};
    static constexpr Rgb info{0x3d, 0xae, 0xe9};
};

}