#include "game/LevelData.h"
#include <stdexcept>
#include <cmath>
#include <cstring>

namespace game {
    namespace {
        struct Reader {
            const std::vector<std::uint8_t>& b;
            size_t p = 0;

            void require(size_t n) {
                if (p > b.size() || n > b.size() - p)
                    throw std::runtime_error("Truncated level data");
            }

            std::uint32_t u32() {
                require(4);
                std::uint32_t v = 0;
                for (unsigned i = 0; i < 4; ++i)
                    v |= std::uint32_t(b[p++]) << (8 * i);
                return v;
            }

            float fp() {
                auto v = u32();
                float f;
                std::memcpy(&f, &v, 4);
                if (!std::isfinite(f))
                    throw std::runtime_error("Invalid level float");
                return f;
            }

            size_t count(size_t stride) {
                auto n = u32();
                if (n > 4096 || n > (b.size() - p) / stride)
                    throw std::runtime_error("Invalid level count");
                return n;
            }

            std::string str() {
                auto n = u32();
                if (!n || n > 4096)
                    throw std::runtime_error("Invalid level string length");
                size_t pad = (size_t(n) + 3) & ~size_t(3);
                require(pad);
                if (b[p + n - 1] != 0)
                    throw std::runtime_error("Invalid level string");
                std::string s(b.begin() + p, b.begin() + p + n - 1);
                p += pad;
                return s;
            }

            void body(LevelData& out) {
                auto n = count(8);
                for (size_t i = 0; i < n; ++i)
                    out.points.push_back({fp(), fp()});
                n = count(4);
                for (size_t i = 0; i < n; ++i) {
                    auto m = count(24);
                    std::vector<LevelPlacement> pattern;
                    for (size_t j = 0; j < m; ++j) {
                        LevelPlacement a{fp(), fp(), fp(), fp(), fp(), u32()};
                        if (a.scale <= 0 || a.scale > 100 || std::abs(a.x) > 10000 ||
                            std::abs(a.y) > 10000)
                            throw std::runtime_error("Invalid level placement");
                        pattern.push_back(a);
                    }
                    if (pattern.empty())
                        throw std::runtime_error("Empty level pattern");
                    out.patterns.push_back(std::move(pattern));
                }
                n = count(8);
                for (size_t i = 0; i < n; ++i)
                    out.tailPoints.push_back({fp(), fp()});
                for (auto& v : out.tailWords)
                    v = u32();
                if (p != b.size())
                    throw std::runtime_error("Trailing level data");
            }
        };
    } // namespace

    LevelData LevelData::parse(const std::vector<std::uint8_t>& bytes) {
        Reader r{bytes};
        LevelData out;
        out.music = r.str();
        out.background = r.str();
        out.seams = r.str();
        out.stars = r.str();
        // Retain support for header-only fixtures.
        if (r.p < bytes.size())
            r.body(out);
        return out;
    }

    LevelData LevelData::parseLegacy(const std::vector<std::uint8_t>& bytes) {
        Reader r{bytes};
        LevelData out;
        for (int i = 0; i < 4; ++i)
            if (r.u32() != 1 || r.u32() != 0)
                throw std::runtime_error("Unknown legacy level header");
        r.body(out);
        return out;
    }
} // namespace game
