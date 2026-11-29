#include "game/LevelData.h"
#include <stdexcept>
namespace game {
    LevelData LevelData::parse(const std::vector<std::uint8_t> &b) {
        size_t p = 0;
        auto str = [&]() {
            if (b.size() - p < 4)
                throw std::runtime_error("Truncated level string length");
            unsigned n = unsigned(b[p]) | (unsigned(b[p + 1]) << 8) | (unsigned(b[p + 2]) << 16) |
                         (unsigned(b[p + 3]) << 24);
            p += 4;
            if (!n || n > b.size() - p || b[p + n - 1] != 0)
                throw std::runtime_error("Invalid level string");
            std::string s(reinterpret_cast<const char *>(b.data() + p), n - 1);
            p += n;
            size_t aligned = (p + 3) & ~size_t(3);
            if (aligned > b.size())
                throw std::runtime_error("Truncated level padding");
            p = aligned;
            return s;
        };
        return {str(), str(), str(), str()};
    }
} // namespace game
