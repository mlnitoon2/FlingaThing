#include "game/OriginalMenu.h"
#include "sys/script/LuaScript2.h"
#include <algorithm>
#include <utility>
#include <stdexcept>
namespace game {
    using sys::menu_redux::Property;
    using Args = std::vector<Property>;
    namespace {
        int num(const Args &a, size_t i, int def = 0) {
            if (i < a.size())
                if (auto *v = std::get_if<double>(&a[i]); v && *v >= -1000 && *v <= 1000)
                    return int(*v);
            return def;
        }
        std::string str(const Args &a, size_t i) {
            if (i < a.size())
                if (auto *v = std::get_if<std::string>(&a[i]))
                    return *v;
            return {};
        }
    } // namespace
    OriginalMenu::OriginalMenu(const std::filesystem::path &root) : menu_(root) {
        try {
            strings_.loadLegacyTable(sys::File::readAll(root / "text/master_text.bin"),
                                     sys::File::readAll(root / "text/en.utf8"));
            menu_.setLocalization(&strings_);
        } catch (const std::exception &) {
        }
        store_ = sys::store::StoreData::load(root / "xml_bin/store_def.bin");
        menu_.resize(320, 480);
        menu_.configure = [this](auto &m) {
            m.localizeText = [this](const std::string &key) { return strings_.getText(key); };
            m.loadNamedAnimations("xml_resources/suckies_animation.xml");
            m.mapAnimationTexture("gfx/textSpritesTemp", "xml_resources/textSpritesAnim.xml",
                                  "gfx/textSpritesTemp_en.png");
            m.mapAnimationTexture("gfx/menuSprites1", "xml_resources/menuSpritesAnim.xml",
                                  "gfx/menuSprites1.png");
            m.mapAnimationTexture("gfx/gameSprites1", "xml_resources/gameSpritesAnim.xml",
                                  "gfx/gameSprites1.png");
            m.mapAnimationTexture("gfx/xmodeSprites1", "xml_resources/xmodeSpritesAnim.xml",
                                  "gfx/xmodeSprites1.png");
            m.mapAnimationTexture("gfx/storeSprites1", "xml_resources/storeSpritesAnim.xml",
                                  "gfx/storeSprites1.png");
            m.mapAnimationTexture("gfx/menus/character_select_sheet",
                                  "xml_resources/suckies_portraits.xml",
                                  "gfx/menus/character_select_sheet.png");
            m.mapAnimationTexture("gfx/menus/character_portraits",
                                  "xml_resources/suckies_portraits.xml",
                                  "gfx/menus/character_select_sheet.png");
            m.mapAnimationTexture("gfx/menus/button_border_stars_anim",
                                  "xml_resources/spriteAnimations.xml",
                                  "gfx/menus/button_border_stars_anim.png");
            m.playMP3 = [this](const std::string &path, int) { musicRequest_ = path; };
            m.playSoundFx = [this](const std::string &path) {
                if (sound_)
                    soundRequest_ = path;
            };
        };
        menu_.configureLua = [this](auto &lua) {
            auto bind = [&](const char *n, sys::script::LuaScript2::GameFunction fn) {
                lua.bindGameFunction(n, std::move(fn));
            };
            bind("fetchMenuBackground", [](const Args &a) -> Property {
                return "gfx/menus/menu_BG0" + std::to_string(std::clamp(num(a, 0), 0, 2)) + ".png";
            });
            bind("lastPlayedWorld", [this](const Args &) -> Property { return double(world_); });
            bind("setLastPlayedWorld", [this](const Args &a) -> Property {
                world_ = std::clamp(num(a, 0), 0, 2);
                return {};
            });
            bind("lastPlayedChar", [this](const Args &) -> Property { return double(character_); });
            bind("getLocalizedText",
                 [this](const Args &a) -> Property { return strings_.getText(str(a, 0)); });
            bind("fetchWorldTarp", [](const Args &a) -> Property {
                return "gfx/menus/world_select_0" + std::to_string(std::clamp(num(a, 0), 0, 2)) +
                       ".png";
            });
            bind("swapPreloadedBG", [this](const Args &a) -> Property {
                if (auto *m = menu_.top()) {
                    auto bg = m->find(m->root(), "bg");
                    if (bg) {
                        auto sprite = m->find(bg, "Sprite");
                        if (sprite)
                            m->node(sprite).set("spriteName",
                                                "gfx/menus/menu_BG0" +
                                                    std::to_string(std::clamp(num(a, 0), 0, 2)) +
                                                    ".png");
                    }
                }
                return {};
            });
            bind("getButtonFont",
                 [](const Args &) -> Property { return std::string("font_main_suckies"); });
            bind("getTextFont",
                 [](const Args &) -> Property { return std::string("font_main_suckies"); });
            bind("isFirstPlay", [this](const Args &) -> Property { return first_ ? 1. : 0.; });
            bind("loadGame", [this](const Args &a) -> Property {
                character_ = std::clamp(num(a, 0, 1), 1, 5);
                world_ = std::clamp(num(a, 1), 0, 2);
                start_ = true;
                first_ = false;
                return {};
            });
            bind("isMusicOn", [this](const Args &) -> Property { return music_ ? 1. : 0.; });
            bind("isSoundOn", [this](const Args &) -> Property { return sound_ ? 1. : 0.; });
            bind("pressedMusicButton", [this](const Args &) -> Property {
                music_ = !music_;
                if (music_)
                    musicRequest_ = "audio/music/menu_music";
                return {};
            });
            bind("pressedSfxButton", [this](const Args &) -> Property {
                sound_ = !sound_;
                return {};
            });
            bind("versionNumber", [](const Args &) -> Property { return std::string("1.0"); });
            bind("resetTutorials", [this](const Args &) -> Property {
                first_ = true;
                return {};
            });
            bind("saveGame", [](const Args &) -> Property { return {}; });
            bind("getCurrency", [this](const Args &a) -> Property {
                for (const auto &c : store_.currency)
                    if (c.name == str(a, 0))
                        return double(c.initialAmount);
                return 0.;
            });
            bind("haveItem", [this](const Args &a) -> Property {
                auto *v = item(str(a, 0), num(a, 1, -1));
                return v && v->purchased > 0 ? 1. : 0.;
            });
            bind("itemPrice", [this](const Args &a) -> Property {
                auto *v = item(str(a, 0), num(a, 1, -1));
                return v ? double(v->price) : 0.;
            });
            bind("itemTitle", [this](const Args &a) -> Property {
                auto *v = item(str(a, 0), num(a, 1, -1));
                return v ? strings_.getText(v->title) : std::string{};
            });
            bind("itemDesc", [this](const Args &a) -> Property {
                auto *v = item(str(a, 0), num(a, 1, -1));
                return v ? strings_.getText(v->desc) : std::string{};
            });
            bind("buyItem", [](const Args &) -> Property { return 0.; });
            bind("fetchAnnouncement", [](const Args &) -> Property { return std::string{}; });
            bind("fetchAnnouncementLink", [](const Args &) -> Property { return std::string{}; });
            bind("showOpenFeint", [](const Args &) -> Property { return {}; });
            lua.run("charselection=lua_sys.lastPlayedChar()-1; "
                    "worldselection=lua_sys.lastPlayedWorld()");
        };
        title();
    }
    const sys::store::StoreItem *OriginalMenu::item(const std::string &group, int index) const {
        auto *g = store_.GetGroup(group);
        return g && index >= 0 && size_t(index) < g->item.size() ? &g->item[size_t(index)]
                                                                 : nullptr;
    }
    void OriginalMenu::title() {
        menu_.loadMenuFromXml("suckies_title_screen");
        if (!menu_.top())
            throw std::runtime_error("Original title menu failed to load");
    }
    void OriginalMenu::tick(float dt) {
        menu_.tick(std::clamp(dt, 0.f, .1f));
    }
    void OriginalMenu::touch(int action, float x, float y) {
        if (action == 0)
            menu_.touchDown(x, y);
        else if (action == 1)
            menu_.touchUp(x, y);
        else if (action == 2)
            menu_.touchDrag(x, y);
        else if (action == 3)
            menu_.touchCancel(0);
        else if (action == 4) {
            if (menu_.depth() > 1)
                menu_.popMenu();
            else
                title();
        }
    }
    bool OriginalMenu::takeStart() {
        return std::exchange(start_, false);
    }
    std::string OriginalMenu::takeMusic() {
        return std::exchange(musicRequest_, {});
    }
    std::string OriginalMenu::takeSound() {
        return std::exchange(soundRequest_, {});
    }
    const sys::gfx::Image &OriginalMenu::render() {
        std::fill(image_.pixels.begin(), image_.pixels.end(), sys::gfx::Color{0, 0, 0, 255});
        menu_.submit(gfx_);
        gfx_.RenderScreen(image_);
        return image_;
    }
} // namespace game
