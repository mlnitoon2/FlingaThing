#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace game {
    struct LevelData {
        std::string music, background, seams, stars;
        static LevelData parse(const std::vector<std::uint8_t> &bytes);
    };
} // namespace game
