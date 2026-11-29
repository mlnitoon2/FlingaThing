#pragma once
#include "sys/menu_redux/MenuReduxContext.h"
#include "sys/gfx/Gfx.h"
#include "sys/store/StoreData.h"
#include "game/PlayerProgress.h"
#include <filesystem>
#include <string>

namespace game {
    class OriginalMenu {
      public:
        explicit OriginalMenu(const std::filesystem::path& root);
        void title();
        void tick(float dt);
        void resize(int width, int height);
        void touch(int action, float x, float y);
        bool takeStart();

        bool musicOn() const {
            return progress_.music;
        }

        bool soundOn() const {
            return progress_.sound;
        }

        int character() const {
            return progress_.character;
        }

        int world() const {
            return progress_.world;
        }

        int extraShots() const;

        const PlayerProgress& progress() const {
            return progress_;
        }

        bool buy(const std::string& group, int index);
        void save();
        bool takeFeed();

        int feedCharacter() const {
            return feedCharacter_;
        }

        bool feed();
        void creditFruit(int count);
        void finishFeed();
        bool feedingAvailable() const;
        std::string takeMusic();
        std::string takeSound();
        const sys::gfx::Image& render();

        sys::menu_redux::MenuRuntime* top() {
            return menu_.top();
        }

      private:
        sys::localization::LocalizationManager strings_;
        sys::menu_redux::MenuReduxContext menu_;
        sys::gfx::GfxManager gfx_;
        sys::gfx::Image image_{320, 480, {0, 0, 0, 255}};
        bool start_ = false, feedRequested_ = false;
        int feedCharacter_ = 0;
        PlayerProgress progress_;
        std::filesystem::path savePath_;
        std::string musicRequest_, soundRequest_;
        sys::store::StoreData store_;
        const sys::store::StoreItem* item(const std::string& group, int index) const;
        bool owns(const sys::store::StoreItem* item) const;
        const sys::store::StoreItem* displayItem(const std::string& group, int index) const;
        const sys::store::StoreItem* nextItem(const std::string& group, int index) const;
        int returnChar_ = 0, returnPup_ = 0, returnWorld_ = 0;
    };
} // namespace game
