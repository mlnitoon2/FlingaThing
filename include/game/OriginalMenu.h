#pragma once
#include "sys/menu_redux/MenuReduxContext.h"
#include "sys/gfx/Gfx.h"
#include "sys/store/StoreData.h"
#include <filesystem>
#include <string>
namespace game {
    class OriginalMenu {
      public:
        explicit OriginalMenu(const std::filesystem::path &root);
        void title();
        void tick(float dt);
        void touch(int action, float x, float y);
        bool takeStart();
        bool musicOn() const {
            return music_;
        }
        bool soundOn() const {
            return sound_;
        }
        std::string takeMusic();
        std::string takeSound();
        const sys::gfx::Image &render();
        sys::menu_redux::MenuRuntime *top() {
            return menu_.top();
        }

      private:
        sys::localization::LocalizationManager strings_;
        sys::menu_redux::MenuReduxContext menu_;
        sys::gfx::GfxManager gfx_;
        sys::gfx::Image image_{320, 480, {0, 0, 0, 255}};
        bool start_ = false, music_ = true, sound_ = true, first_ = true;
        std::string musicRequest_, soundRequest_;
        sys::store::StoreData store_;
        const sys::store::StoreItem *item(const std::string &group, int index) const;
        int world_ = 0, character_ = 1;
    };
} // namespace game
