#include "game/GameplayContext.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace game {
    GameplayContext::GameplayContext(unsigned seed) {
        reset(seed);
    }

    void GameplayContext::setLevelData(LevelData data) {
        worldData_ = std::move(data);
    }

    void GameplayContext::reset(unsigned seed, int extraShots) {
        rng_ = seed ? seed : 1;
        shots_ = 10 + std::clamp(extraShots, 0, 5);
        score_ = 0;
        fruitCollected_ = 0;
        level_ = 1;
        accumulator_ = 0;
        cameraOffset_ = 0;
        scrollProgress_ = 1;
        player_ = PlayerEntity{};
        populate();
    }

    void GameplayContext::populate() {
        bubbles_.clear();
        platformAvailable_ = false;
        auto next = [&]() {
            rng_ = 1664525u * rng_ + 1013904223u;
            return float(rng_ >> 8) / 16777216.f;
        };
        if (!worldData_.patterns.empty()) {
            if (!worldData_.points.empty()) {
                const auto& point =
                    worldData_.points[(size_t(level_ - 1) + 4) % worldData_.points.size()];
                platform_ = {std::clamp(point.x, 60.f, 260.f), std::clamp(point.y, 90.f, 300.f)};
                platformAvailable_ = true;
            }
            const auto& pattern =
                worldData_.patterns[std::min(size_t(level_ - 1), worldData_.patterns.size() - 1)];
            for (const auto& p : pattern)
                bubbles_.push_back({{p.x, p.y}, false, false, {p.motionX, p.motionY}, p.scale});
            // Fruit location and chance are not yet recovered: use the original auxiliary point
            // table.
            if (!worldData_.points.empty()) {
                const auto& point =
                    worldData_.points[size_t(level_ - 1) % worldData_.points.size()];
                bubbles_.push_back({{point.x, point.y}, false, true, {}, 1});
            }
            return;
        }
        for (int row = 0; row < 4; ++row)
            for (int col = 0; col < 4; ++col)
                bubbles_.push_back({{45.f + col * 75.f + (next() - .5f) * 22.f,
                                     85.f + row * 65.f + (next() - .5f) * 24.f},
                                    false,
                                    (row * 4 + col + level_) % 7 == 0});
    }

    bool GameplayContext::fling(Vec2 pull) {
        if (scrollProgress_ < 1 || player_.flying || (shots_ <= 0 && !player_.climbing) ||
            !std::isfinite(pull.x) || !std::isfinite(pull.y))
            return false;
        float length = std::hypot(pull.x, pull.y);
        if (length < 8.f || pull.y < 3.f)
            return false;
        float scale = std::min(length, 100.f) / length;
        player_.velocity = {-pull.x * scale * 8.f, -pull.y * scale * 10.f};
        player_.flying = true;
        if (player_.climbing) {
            player_.climbing = false;
            platformAvailable_ = false;
        } else
            --shots_;
        return true;
    }

    void GameplayContext::update(float elapsed) {
        if (!std::isfinite(elapsed) || elapsed <= 0)
            return;
        accumulator_ += std::min(elapsed, .1f);
        constexpr float dt = 1.f / 120;
        while (accumulator_ >= dt) {
            step(dt);
            accumulator_ -= dt;
        }
    }

    void GameplayContext::step(float dt) {
        if (scrollProgress_ < 1) {
            scrollProgress_ = std::min(1.f, scrollProgress_ + dt * 2.f);
            return;
        }
        for (auto& b : bubbles_)
            if (!b.collected) {
                b.position.x += b.velocity.x * dt;
                b.position.y += b.velocity.y * dt;
                if (b.position.x < 18 || b.position.x > 302) {
                    b.position.x = std::clamp(b.position.x, 18.f, 302.f);
                    b.velocity.x = -b.velocity.x;
                }
                if (b.position.y < 45 || b.position.y > 335) {
                    b.position.y = std::clamp(b.position.y, 45.f, 335.f);
                    b.velocity.y = -b.velocity.y;
                }
            }
        if (!player_.flying)
            return;
        auto& p = player_.position;
        auto& v = player_.velocity;
        const float prevY = p.y;
        v.y += 650.f * dt;
        p.x += v.x * dt;
        p.y += v.y * dt;
        if (p.x < 20) {
            p.x = 20;
            v.x = std::abs(v.x) * .85f;
        }
        if (p.x > 300) {
            p.x = 300;
            v.x = -std::abs(v.x) * .85f;
        }
        if (p.y < 35) {
            p.y = 35;
            v.y = std::abs(v.y) * .7f;
        }
        for (auto& b : bubbles_)
            if (!b.collected &&
                std::hypot(p.x - b.position.x, p.y - b.position.y) < 13.f + 16.f * b.scale) {
                b.collected = true;
                score_ += b.fruit ? 20 : 10;
                if (b.fruit)
                    ++fruitCollected_;
            }

        if (platformAvailable_ && v.y > 0 && prevY <= platform_.y - 24 && p.y >= platform_.y - 24 &&
            std::abs(p.x - platform_.x) < 50) {
            p.y = platform_.y - 24;
            v = {};
            player_.flying = false;
            player_.climbing = true;
            return;
        }
        if (p.y >= 420 && v.y >= 0) {
            p.y = 420;
            v = {};
            player_.flying = false;
            if (std::all_of(bubbles_.begin(), bubbles_.end(),
                            [](const auto& b) { return b.fruit || b.collected; })) {
                ++level_;
                populate();
                cameraOffset_ += 320;
                scrollProgress_ = 0;
            }
        }
    }
} // namespace game
