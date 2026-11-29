#pragma once
#include <vector>
#include <cstdint>
#include "game/LevelData.h"

namespace game {
    struct Vec2 {
        float x = 0, y = 0;
    };

    struct PlayerEntity {
        Vec2 position{160, 420}, velocity{};
        bool flying = false;
        bool climbing = false;
    };

    struct CollectableEntity {
        Vec2 position;
        bool collected = false;
        bool fruit = false;
        Vec2 velocity{};
        float scale = 1;
    };

    class GameplayContext {
      public:
        explicit GameplayContext(unsigned seed = 1);
        void reset(unsigned seed = 1, int extraShots = 0);
        void setLevelData(LevelData data);

        float cameraOffset() const {
            return cameraOffset_;
        }

        float scrollProgress() const {
            return scrollProgress_;
        }

        bool fling(Vec2 pull);

        bool platformAvailable() const {
            return platformAvailable_;
        }

        Vec2 platform() const {
            return platform_;
        }

        void update(float elapsed);

        const PlayerEntity& player() const {
            return player_;
        }

        const std::vector<CollectableEntity>& bubbles() const {
            return bubbles_;
        }

        int shots() const {
            return shots_;
        }

        int fruitCollected() const {
            return fruitCollected_;
        }

        int score() const {
            return score_;
        }

        int level() const {
            return level_;
        }

        bool gameOver() const {
            return shots_ == 0 && !player_.flying && !player_.climbing;
        }

      private:
        void populate();
        void step(float dt);
        std::uint32_t rng_ = 1;
        PlayerEntity player_;
        std::vector<CollectableEntity> bubbles_;
        int shots_ = 10, score_ = 0, level_ = 1, fruitCollected_ = 0;
        float accumulator_ = 0;
        LevelData worldData_;
        Vec2 platform_{};
        bool platformAvailable_ = false;
        float cameraOffset_ = 0, scrollProgress_ = 1;
    };
} // namespace game
