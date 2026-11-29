#pragma once
#include <cstdint>
#include <vector>

namespace game {
    struct SpriteFrame {
        float duration, left, top, right, bottom;
    };

    struct SpriteAnimation {
        std::uint32_t flag;
        std::vector<SpriteFrame> frames;
        const SpriteFrame& frameAt(float seconds, bool loop) const;
    };

    std::vector<SpriteAnimation> parseSpriteAnimations(const std::vector<std::uint8_t>& bytes);
} // namespace game
