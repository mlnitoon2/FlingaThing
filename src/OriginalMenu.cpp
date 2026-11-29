#include "game/OriginalMenu.h"
#include "sys/script/LuaScript2.h"
#include <algorithm>
#include <utility>
#include <stdexcept>
#include <iomanip>
#include <sstream>

namespace game {
    using sys::menu_redux::Property;
    using Args = std::vector<Property>;

    namespace {
        int num(const Args& a, size_t i, int def = 0) {
            if (i < a.size())
                if (auto* v = std::get_if<double>(&a[i]); v && *v >= -1000 && *v <= 1000)
                    return int(*v);
            return def;
        }

        std::string str(const Args& a, size_t i) {
            if (i < a.size())
                if (auto* v = std::get_if<std::string>(&a[i]))
                    return *v;
            return {};
        }
    } // namespace

    OriginalMenu::OriginalMenu(const std::filesystem::path& root) : menu_(root) {
        try {
            strings_.loadLegacyTable(sys::File::readAll(root / "text/master_text.bin"),
                                     sys::File::readAll(root / "text/en.utf8"));
            menu_.setLocalization(&strings_);
        } catch (const std::exception&) {
        }
        store_ = sys::store::StoreData::load(root / "xml_bin/store_def.bin");
        savePath_ = root.parent_path() / "fling-progress-v1.txt";
        for (const auto& c : store_.currency)
            if (c.name == "stars")
                progress_.stars = std::max(0, c.initialAmount);
        progress_.load(savePath_);
        if (!owns(item("character", progress_.character - 1)))
            progress_.character = 1;
        if (!owns(item("world", progress_.world)))
            progress_.world = 0;
        menu_.resize(320, 480);
        menu_.configure = [this](auto& m) {
            m.earlyPortraitLayout = true;
            m.templateDefaults["template_animspritebutton"]["$text"] = "";
            m.localizeText = [this](const std::string& key) { return strings_.getText(key); };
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
            m.playMP3 = [this](const std::string& path, int) { musicRequest_ = path; };
            m.playSoundFx = [this](const std::string& path) {
                if (progress_.sound)
                    soundRequest_ = path;
            };
        };
        menu_.configureLua = [this](auto& lua) {
            auto bind = [&](const char* n, sys::script::LuaScript2::GameFunction fn) {
                lua.bindGameFunction(n, std::move(fn));
            };
            bind("fetchMenuBackground", [](const Args& a) -> Property {
                return "gfx/menus/menu_BG0" + std::to_string(std::clamp(num(a, 0), 0, 2)) + ".png";
            });
            bind("lastPlayedWorld",
                 [this](const Args&) -> Property { return double(progress_.world); });
            bind("setLastPlayedWorld", [this](const Args& a) -> Property {
                int world = std::clamp(num(a, 0), 0, 2);
                if (owns(item("world", world)))
                    progress_.world = world;
                return {};
            });
            bind("lastPlayedChar",
                 [this](const Args&) -> Property { return double(progress_.character); });
            bind("getLocalizedText",
                 [this](const Args& a) -> Property { return strings_.getText(str(a, 0)); });
            bind("fetchPortrait", [](const Args& a) -> Property {
                int index = std::clamp(num(a, 0, 1), 1, 5);
                return "gfx/portraits/portrait_thing0" + std::to_string(index) + "_A.png";
            });
            bind("fetchWorldTarp", [](const Args& a) -> Property {
                return "gfx/menus/world_select_0" + std::to_string(std::clamp(num(a, 0), 0, 2)) +
                       ".png";
            });
            bind("swapPreloadedBG", [this](const Args& a) -> Property {
                if (auto* m = menu_.top()) {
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
                 [](const Args&) -> Property { return std::string("font_main_suckies"); });
            bind("getTextFont",
                 [](const Args&) -> Property { return std::string("font_main_suckies"); });
            bind("isFirstPlay",
                 [this](const Args&) -> Property { return progress_.first ? 1. : 0.; });
            bind("loadGame", [this](const Args& a) -> Property {
                int character = std::clamp(num(a, 0, 1), 1, 5), world = std::clamp(num(a, 1), 0, 2);
                if (!owns(item("character", character - 1)) || !owns(item("world", world)))
                    return {};
                progress_.character = character;
                progress_.world = world;
                start_ = true;
                progress_.first = false;
                save();
                return {};
            });
            bind("isMusicOn",
                 [this](const Args&) -> Property { return progress_.music ? 1. : 0.; });
            bind("isSoundOn",
                 [this](const Args&) -> Property { return progress_.sound ? 1. : 0.; });
            bind("pressedMusicButton", [this](const Args&) -> Property {
                progress_.music = !progress_.music;
                if (progress_.music)
                    musicRequest_ = "audio/music/menu_music";
                return {};
            });
            bind("pressedSfxButton", [this](const Args&) -> Property {
                progress_.sound = !progress_.sound;
                return {};
            });
            bind("versionNumber", [](const Args&) -> Property { return std::string("1.0"); });
            bind("resetTutorials", [this](const Args&) -> Property {
                progress_.first = true;
                return {};
            });
            bind("saveGame", [this](const Args&) -> Property {
                save();
                return {};
            });
            bind("setReturnChar", [this](const Args& a) -> Property {
                returnChar_ = std::clamp(num(a, 0), 0, 4);
                return {};
            });
            bind("setReturnPup", [this](const Args& a) -> Property {
                returnPup_ = std::clamp(num(a, 0), 0, 3);
                return {};
            });
            bind("setReturnWorld", [this](const Args& a) -> Property {
                returnWorld_ = std::clamp(num(a, 0), 0, 2);
                return {};
            });
            bind("returnChar", [this](const Args&) -> Property { return double(returnChar_); });
            bind("returnPup", [this](const Args&) -> Property { return double(returnPup_); });
            bind("returnWorld", [this](const Args&) -> Property { return double(returnWorld_); });
            bind("lastFedChar",
                 [this](const Args&) -> Property { return double(progress_.lastFed); });
            bind("setLastFedChar", [this](const Args& a) -> Property {
                progress_.lastFed = std::clamp(num(a, 0, 1), 1, 5);
                save();
                return {};
            });
            bind("getHunger", [this](const Args& a) -> Property {
                return double(progress_.hunger[std::clamp(num(a, 0), 0, 4)]);
            });
            bind("loadFeedingGround", [this](const Args& a) -> Property {
                int index = std::clamp(num(a, 0, progress_.lastFed) - 1, 0, 4);
                if (!owns(item("character", index)))
                    return {};
                feedCharacter_ = index;
                feedRequested_ = true;
                progress_.lastFed = index + 1;
                save();
                return {};
            });
            bind("getTotalFruit",
                 [this](const Args&) -> Property { return double(progress_.fruit); });
            // Discontinued external integrations remain unavailable, not simulated.
            for (auto name : {"sendFlurryEvent", "followingOnTwitter", "likedOnFacebook",
                              "ratedGame", "onMailingList", "hasMailedFriend", "facebookLike",
                              "twitterFollow", "rateGame", "mailFriend", "mailingList"})
                bind(name, [](const Args&) -> Property { return 0.; });
            bind("getCurrency", [this](const Args& a) -> Property {
                if (str(a, 0) == "stars")
                    return double(progress_.stars);
                return 0.;
            });
            bind("haveItem", [this](const Args& a) -> Property {
                auto* v = item(str(a, 0), num(a, 1, -1));
                return v && !nextItem(str(a, 0), num(a, 1, -1)) ? 1. : 0.;
            });
            bind("itemPrice", [this](const Args& a) -> Property {
                auto* v = displayItem(str(a, 0), num(a, 1, -1));
                return v ? double(v->price) : 0.;
            });
            bind("itemTitle", [this](const Args& a) -> Property {
                auto* v = displayItem(str(a, 0), num(a, 1, -1));
                return v ? strings_.getText(v->title) : std::string{};
            });
            bind("itemDesc", [this](const Args& a) -> Property {
                auto* v = displayItem(str(a, 0), num(a, 1, -1));
                return v ? strings_.getText(v->desc) : std::string{};
            });
            bind("buyItem", [this](const Args& a) -> Property {
                return buy(str(a, 0), num(a, 1, -1)) ? 1. : 0.;
            });
            bind("canBeBought", [this](const Args& a) -> Property {
                auto g = store_.GetGroup(str(a, 0));
                auto v = nextItem(str(a, 0), num(a, 1, -1));
                return g && g->currency == "stars" && v && v->price >= 0 &&
                               progress_.stars >= v->price
                           ? 1.
                           : 0.;
            });
            bind("itemAnim", [this](const Args& a) -> Property {
                auto v = displayItem(str(a, 0), num(a, 1, -1));
                return v ? v->anim : std::string{};
            });
            bind("itemAnimFrame", [this](const Args& a) -> Property {
                auto v = displayItem(str(a, 0), num(a, 1, -1));
                return v ? double(v->frame) : 0.;
            });
            bind("itemRealPrice", [this](const Args& a) -> Property {
                auto v = item(str(a, 0), num(a, 1, -1));
                if (!v)
                    return std::string{};
                std::ostringstream price;
                price << "$" << std::fixed << std::setprecision(2) << v->price / 100.0;
                return price.str();
            });
            bind("fetchAnnouncement", [](const Args&) -> Property { return std::string{}; });
            bind("fetchAnnouncementLink", [](const Args&) -> Property { return std::string{}; });
            bind("showOpenFeint", [](const Args&) -> Property { return {}; });
            lua.run("charselection=lua_sys.lastPlayedChar()-1; "
                    "worldselection=lua_sys.lastPlayedWorld()");
        };
        title();
    }

    const sys::store::StoreItem* OriginalMenu::item(const std::string& group, int index) const {
        auto* g = store_.GetGroup(group);
        return g && index >= 0 && size_t(index) < g->item.size() ? &g->item[size_t(index)]
                                                                 : nullptr;
    }

    bool OriginalMenu::owns(const sys::store::StoreItem* v) const {
        return v && (v->purchased > 0 || progress_.owns(v->name));
    }

    const sys::store::StoreItem* OriginalMenu::nextItem(const std::string& group, int index) const {
        auto* v = item(group, index);
        while (v && owns(v))
            v = v->item.empty() ? nullptr : &v->item.front();
        return v;
    }

    const sys::store::StoreItem* OriginalMenu::displayItem(const std::string& group,
                                                           int index) const {
        auto* v = item(group, index);
        while (v && owns(v) && !v->item.empty())
            v = &v->item.front();
        return v;
    }

    bool OriginalMenu::buy(const std::string& group, int index) {
        auto* g = store_.GetGroup(group);
        auto* v = nextItem(group, index);
        if (!g || g->currency != "stars" || !v || v->max != 1)
            return false;
        auto previous = progress_;
        if (!progress_.buy(v->name, v->price))
            return false;
        try {
            save();
        } catch (...) {
            progress_ = std::move(previous);
            return false;
        }
        return true;
    }

    int OriginalMenu::extraShots() const {
        int count = 0;
        for (auto* v = item("powerup", 3); v && owns(v);
             v = v->item.empty() ? nullptr : &v->item.front())
            ++count;
        return std::clamp(count, 0, 5);
    }

    bool OriginalMenu::takeFeed() {
        return std::exchange(feedRequested_, false);
    }

    bool OriginalMenu::feedingAvailable() const {
        return progress_.fruit > 0 && progress_.hunger[feedCharacter_] < 50;
    }

    bool OriginalMenu::feed() {
        auto old = progress_;
        if (!progress_.feed(feedCharacter_))
            return false;
        try {
            save();
            return true;
        } catch (...) {
            progress_ = std::move(old);
            return false;
        }
    }

    void OriginalMenu::creditFruit(int count) {
        auto old = progress_;
        progress_.addFruit(count);
        try {
            save();
        } catch (...) {
            progress_ = std::move(old);
            throw;
        }
    }

    void OriginalMenu::finishFeed() {
        title();
    }

    void OriginalMenu::save() {
        progress_.save(savePath_);
    }

    void OriginalMenu::title() {
        menu_.loadMenuFromXml("suckies_title_screen");
        if (!menu_.top())
            throw std::runtime_error("Original title menu failed to load");
    }

    void OriginalMenu::resize(int width, int height) {
        if (width < 320 || height < 480 || width > 2048 || height > 2048)
            throw std::invalid_argument("Invalid original menu viewport");
        if (image_.width == width && image_.height == height)
            return;
        menu_.touchCancel(0);
        menu_.resize(width, height);
        image_ = sys::gfx::Image(width, height, {0, 0, 0, 255});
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

    const sys::gfx::Image& OriginalMenu::render() {
        std::fill(image_.pixels.begin(), image_.pixels.end(), sys::gfx::Color{0, 0, 0, 255});
        menu_.submit(gfx_);
        gfx_.RenderScreen(image_);
        return image_;
    }
} // namespace game
