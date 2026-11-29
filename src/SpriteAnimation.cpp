#include "game/SpriteAnimation.h"
#include <cmath>
#include <cstring>
#include <stdexcept>

namespace game {
    std::vector<SpriteAnimation> parseSpriteAnimations(const std::vector<std::uint8_t>& b) {
        size_t p = 0;
        auto u32 = [&]() {
            if (b.size() - p < 4)
                throw std::runtime_error("Truncated animation");
            std::uint32_t v = std::uint32_t(b[p]) | (std::uint32_t(b[p + 1]) << 8) |
                              (std::uint32_t(b[p + 2]) << 16) | (std::uint32_t(b[p + 3]) << 24);
            p += 4;
            return v;
        };
        auto fp = [&]() {
            auto v = u32();
            float a;
            std::memcpy(&a, &v, 4);
            if (!std::isfinite(a))
                throw std::runtime_error("Nonfinite animation value");
            return a;
        };
        auto count = u32();
        if (!count || count > (b.size() - p) / 28)
            throw std::runtime_error("Invalid animation count");
        std::vector<SpriteAnimation> animations;
        animations.reserve(count);
        for (unsigned i = 0; i < count; ++i) {
            auto flag = u32(), n = u32();
            if (flag > 1 || !n || n > (b.size() - p) / 20)
                throw std::runtime_error("Invalid frame group");
            SpriteAnimation a{flag, {}};
            a.frames.reserve(n);
            for (unsigned j = 0; j < n; ++j) {
                SpriteFrame f{fp(), fp(), fp(), fp(), fp()};
                if (f.duration < 0 || f.left < 0 || f.top < 0 || f.right < f.left ||
                    f.bottom < f.top)
                    throw std::runtime_error("Invalid frame geometry");
                a.frames.push_back(f);
            }
            animations.push_back(std::move(a));
        }
        if (p != b.size())
            throw std::runtime_error("Trailing animation data");
        return animations;
    }

    const SpriteFrame& SpriteAnimation::frameAt(float seconds, bool loop) const {
        if (frames.empty())
            throw std::runtime_error("Empty frame group");
        if (!std::isfinite(seconds) || seconds < 0)
            seconds = 0;
        float total = 0;
        for (const auto& f : frames)
            total += f.duration;
        if (total <= 0)
            return frames.front();
        if (loop)
            seconds = std::fmod(seconds, total);
        else if (seconds >= total)
            return frames.back();
        for (const auto& f : frames) {
            if (seconds < f.duration)
                return f;
            seconds -= f.duration;
        }
        return frames.back();
    }
} // namespace game
