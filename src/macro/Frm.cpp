#include "Frm.hpp"

#include <algorithm>
#include <cstring>

namespace {
    void put(std::vector<std::uint8_t>& out, std::uint32_t value, int bytes) {
        for (int i = 0; i < bytes; ++i) out.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
    }

    struct Reader {
        std::uint8_t const* data;
        std::size_t size;
        std::size_t pos = 0;

        bool has(std::size_t n) const { return size - pos >= n; }
        std::uint32_t get(int bytes) {
            std::uint32_t value = 0;
            for (int i = 0; i < bytes; ++i) value |= std::uint32_t(data[pos++]) << (8 * i);
            return value;
        }
    };
}

std::vector<std::uint8_t> frm::encode(Macro const& macro) {
    std::vector<std::uint8_t> out;
    std::size_t nameSize = std::min<std::size_t>(macro.levelName.size(), 0xFFFF);
    out.reserve(22 + nameSize + macro.inputs.size() * 5);

    out.insert(out.end(), {'F', 'R', 'M', '1'});
    put(out, kVersion, 2);
    put(out, 0, 2);
    put(out, static_cast<std::uint32_t>(macro.levelID), 4);
    std::uint32_t tpsBits;
    std::memcpy(&tpsBits, &macro.tps, 4);
    put(out, tpsBits, 4);
    put(out, static_cast<std::uint32_t>(nameSize), 2);
    out.insert(out.end(), macro.levelName.begin(), macro.levelName.begin() + nameSize);
    put(out, static_cast<std::uint32_t>(macro.inputs.size()), 4);
    for (auto const& in : macro.inputs) {
        put(out, in.tick, 4);
        out.push_back(static_cast<std::uint8_t>((in.down ? 1 : 0) | (in.player2 ? 2 : 0) | ((in.button & 0x3F) << 2)));
    }
    return out;
}

bool frm::decode(std::uint8_t const* data, std::size_t size, Macro& out, std::string& error) {
    Reader r{data, size};
    if (!r.has(18) || std::memcmp(data, "FRM1", 4) != 0) {
        error = "Not a .frm file.";
        return false;
    }
    r.pos = 4;
    auto version = r.get(2);
    if (version != kVersion) {
        error = version > kVersion
            ? "Made with a newer version of the menu (format " + std::to_string(version) + ")."
            : "Unknown .frm format " + std::to_string(version) + ".";
        return false;
    }
    r.get(2); // flags

    Macro macro;
    macro.levelID = static_cast<std::int32_t>(r.get(4));
    std::uint32_t tpsBits = r.get(4);
    std::memcpy(&macro.tps, &tpsBits, 4);
    auto nameSize = r.get(2);
    if (!r.has(nameSize + 4)) {
        error = "The file is cut off.";
        return false;
    }
    macro.levelName.assign(reinterpret_cast<char const*>(data + r.pos), nameSize);
    r.pos += nameSize;

    auto count = r.get(4);
    if (!r.has(std::size_t(count) * 5)) {
        error = "The file is cut off.";
        return false;
    }
    macro.inputs.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        Input in;
        in.tick = r.get(4);
        auto bits = static_cast<std::uint8_t>(r.get(1));
        in.down = bits & 1;
        in.player2 = bits & 2;
        in.button = bits >> 2;
        macro.inputs.push_back(in);
    }
    // Playback walks the list in order, so keep it sorted even if the file wasn't.
    std::stable_sort(macro.inputs.begin(), macro.inputs.end(),
        [](Input const& a, Input const& b) { return a.tick < b.tick; });
    out = std::move(macro);
    return true;
}
