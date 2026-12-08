#pragma once

// The .frm macro format: a recording of every button press and release in a
// level, by physics tick. Plain C++ with nothing from GD or Geode, so it can
// be tested on its own.
//
// Layout (all numbers little-endian):
//
//   offset  size  field
//   0       4     magic "FRM1"
//   4       2     format version (1)
//   6       2     flags (0, reserved)
//   8       4     level ID (int32, 0 if unknown)
//   12      4     ticks per second (float32, 240 in GD 2.2)
//   16      2     level name length N (uint16)
//   18      N     level name (UTF-8, no terminator)
//   18+N    4     input count C (uint32)
//   22+N    5*C   inputs, sorted by tick:
//                   uint32 tick
//                   uint8  bit 0: pressed (1) or released (0)
//                          bit 1: player 2
//                          bits 2-7: button (1 jump, 2 left, 3 right)

#include <cstdint>
#include <string>
#include <vector>

namespace frm {
    constexpr std::uint16_t kVersion = 1;

    struct Input {
        std::uint32_t tick = 0;
        std::uint8_t button = 1;
        bool player2 = false;
        bool down = false;

        bool operator==(Input const&) const = default;
    };

    struct Macro {
        std::int32_t levelID = 0;
        float tps = 240.f;
        std::string levelName;
        std::vector<Input> inputs;
    };

    std::vector<std::uint8_t> encode(Macro const& macro);

    // Returns false and sets `error` if the data isn't a valid .frm file.
    bool decode(std::uint8_t const* data, std::size_t size, Macro& out, std::string& error);
}
