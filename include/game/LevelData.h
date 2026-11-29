#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <array>

namespace game {
    struct LevelPoint {
        float x, y;
    };

    struct LevelPlacement {
        float x, y, motionX, motionY, scale;
        std::uint32_t flag;
    };

    struct LevelData {
        std::string music, background, seams, stars;
        std::vector<LevelPoint> points;
        std::vector<std::vector<LevelPlacement>> patterns;
        std::vector<LevelPoint> tailPoints;
        std::array<std::uint32_t, 11> tailWords{};
        static LevelData parse(const std::vector<std::uint8_t>& bytes);
        static LevelData parseLegacy(const std::vector<std::uint8_t>& bytes);
    };
} // namespace game
