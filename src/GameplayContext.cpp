#include "game/GameplayContext.h"
#include <algorithm>
#include <cmath>
namespace game {
    GameplayContext::GameplayContext(unsigned seed) {
        reset(seed);
    }
    void GameplayContext::reset(unsigned seed, int extraShots) {
        rng_ = seed ? seed : 1;
        shots_ = 10 + std::clamp(extraShots, 0, 5);
        score_ = 0;
        fruitCollected_ = 0;
        level_ = 1;
        accumulator_ = 0;
        player_ = PlayerEntity{};
        populate();
    }
    void GameplayContext::populate() {
        bubbles_.clear();
        auto next = [&]() {
            rng_ = 1664525u * rng_ + 1013904223u;
            return float(rng_ >> 8) / 16777216.f;
        };
        for (int row = 0; row < 4; ++row)
            for (int col = 0; col < 4; ++col)
                bubbles_.push_back({{45.f + col * 75.f + (next() - .5f) * 22.f,
                                     85.f + row * 65.f + (next() - .5f) * 24.f},
                                    false,
                                    (row * 4 + col + level_) % 7 == 0});
    }
    bool GameplayContext::fling(Vec2 pull) {
        if (player_.flying || shots_ <= 0 || !std::isfinite(pull.x) || !std::isfinite(pull.y))
            return false;
        float length = std::hypot(pull.x, pull.y);
        if (length < 8.f || pull.y < 3.f)
            return false;
        float scale = std::min(length, 100.f) / length;
        player_.velocity = {-pull.x * scale * 8.f, -pull.y * scale * 10.f};
        player_.flying = true;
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
        if (!player_.flying)
            return;
        auto &p = player_.position;
        auto &v = player_.velocity;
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
        for (auto &b : bubbles_)
            if (!b.collected && std::hypot(p.x - b.position.x, p.y - b.position.y) < 29.f) {
                b.collected = true;
                score_ += b.fruit ? 20 : 10;
                if (b.fruit)
                    ++fruitCollected_;
            }
        if (std::all_of(bubbles_.begin(), bubbles_.end(),
                        [](const auto &b) { return b.collected; })) {
            ++level_;
            populate();
        }
        if (p.y >= 420 && v.y >= 0) {
            p.y = 420;
            v = {};
            player_.flying = false;
        }
    }
} // namespace game
