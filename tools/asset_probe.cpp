#include "sys/res/ResourceAEAnim.h"
#include "sys/res/BinarySpriteAnimation.h"
#include "sys/res/AnimationLoader.h"
#include "sys/gfx/CompositionPose.h"
#include "sys/menu_redux/MenuRuntime.h"
#include "game/OriginalMenu.h"
#include "game/LevelData.h"
#include "sys/gfx/AssetImage.h"
#include "sys/store/StoreData.h"
#include "sys/localization/LocalizationManager.h"
#include <filesystem>
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace sys;

void check(bool b, const char* why) {
    if (!b)
        throw std::runtime_error(why);
}

int main(int argc, char** argv) {
    if (argc != 2)
        return 2;
    std::filesystem::path root = argv[1];
    for (auto name :
         {"movingtitle", "bbb_splash", "loading_animation", "intro_anim", "outro_anim",
          "flutes_anim", "level_complete_dance", "logo_anim_horizontal", "logo_anim_vertical"}) {
        auto file = root / "xml_bin" / (std::string(name) + ".bin");
        auto a = res::ResourceAEAnim::Create(file, res::AEFormat::Rev0);
        check(!a.comps.empty(), "Missing composition");
        auto automatic = res::ResourceAEAnim::Create(file);
        check(automatic.comps.size() == a.comps.size(), "Auto composition count");
        if (std::string(name) == "movingtitle") {
            auto& c = a.comps.front();
            check(a.images.size() == 7 && c.layers.size() == 7 && c.width == 320 && c.height == 480,
                  "Original title composition mismatch");
            gfx::CompositionPose p(c, 1.f);
            check(p.layers().size() == 7, "Title pose count");
        }
        std::cout << name << ": " << a.comps.size()
                  << " composition(s), auto=" << res::formatName(automatic.format) << "\n";
    }
    auto p =
        res::parseBinarySpriteAnimations(File::readAll(root / "xml_bin/player_sprite_anim.bin"));
    check(p.size() == 11 && p.front().frames.size() == 4, "Original player frames mismatch");
    res::ResourceLoader empty;
    res::AnimationLoader list;
    check(list.Load((root / "xml_resources/suckies_animation.xml").string().c_str(), empty),
          "Catalog load failed");
    check(list.animations.size() == 44, "Catalog count mismatch");
    auto play = list.FindAnimationDataByID(list.FindAnimationDataIDByName("BUTTON_PLAY"));
    check(play && play->frames.size() == 2 && play->frames[0].cellName == "text_button_play.png" &&
              play->frames[1].cellName == "text_button_play_b.png",
          "Play animation mismatch");
    auto atlas = res::ResourceSpriteSheet::Create(root / "xml_resources/textSpritesAnim.xml");
    check(atlas.findSpriteByName(play->frames[0].cellName) != nullptr, "Play cell missing");
    menu_redux::MenuRuntime menu(root);
    menu.earlyPortraitLayout = true;
    menu.templateDefaults["template_animspritebutton"]["$text"] = "";
    menu.loadNamedAnimations("xml_resources/suckies_animation.xml");
    menu.mapAnimationTexture("gfx/textSpritesTemp", "xml_resources/textSpritesAnim.xml",
                             "gfx/textSpritesTemp_en.png");
    menu.load(root / "menus/suckies_title_screen.xml");
    check(menu.find(menu.root(), "PlayButton") != 0, "Title template not expanded");
    unsigned menusChecked = 0;
    for (const auto& file : std::filesystem::directory_iterator(root / "menus")) {
        if (file.path().extension() != ".xml")
            continue;
        auto expanded = menu.createTemplates(res::loadXML(file.path()));
        auto scan = [&](auto&& self, const res::XmlNode& n) -> void {
            check(n.text.find("\\\"$text\\\"") == std::string::npos,
                  "Unresolved animated button text");
            for (auto& child : n.children)
                self(self, child);
        };
        scan(scan, expanded);
        ++menusChecked;
    }
    check(menusChecked == 40, "Missing original menu definitions");
    std::cout << "Original menu resource probe passed\n";
    localization::LocalizationManager strings;
    strings.loadLegacyTable(File::readAll(root / "text/master_text.bin"),
                            File::readAll(root / "text/en.utf8"));
    check(strings.size() == 287 && strings.getText("SELECT_YOUR_WORLD") == "Select your world",
          "Legacy text mismatch");
    auto storeData = store::StoreData::load(root / "xml_bin/store_def.bin");
    check(storeData.itemGroup.size() == 4 && storeData.GetGroup("character")->item.size() == 5,
          "Store group mismatch");
    check(storeData.GetItem("dongle")->price == 50 && storeData.GetItem("world2")->price == 200,
          "Original store price mismatch");
    int totals[] = {231, 254, 263};
    for (int world = 0; world < 3; ++world) {
        auto level = game::LevelData::parse(
            File::readAll(root / "xml_bin" / ("level" + std::to_string(world) + ".bin")));
        check(level.patterns.size() == 10 && level.points.size() == 8 &&
                  level.tailPoints.size() == 3,
              "Level structure mismatch");
        size_t count = 0;
        for (auto& pattern : level.patterns)
            count += pattern.size();
        check(count == size_t(totals[world]), "Original placement count mismatch");
        auto image = gfx::loadAssetImage(root / level.background);
        check(image.width == 1024 && image.height == 1024, "Original world PVR decode failed");
        std::cout << "World " << world << ": " << count << " original placements\n";
    }
    auto legacy = game::LevelData::parseLegacy(File::readAll(root / "xml_bin/levelData.bin"));
    check(legacy.patterns.size() == 7, "Legacy level patterns mismatch");
    game::OriginalMenu original(root);
    check(original.top() != nullptr, "Original title host unavailable");
    check(original.progress().stars == 0, "Unexpected fresh star balance");
    check(!original.buy("character", 1), "Purchase without stars");
    check(!original.buy("stars", 0), "Real money purchase must be unavailable");
    check(original.extraShots() == 0, "Unexpected starting shot upgrades");
    for (int launch = 0; launch < 3; ++launch) {
        game::OriginalMenu menuAgain(root);
        for (int frame = 0; frame < 360; ++frame) {
            menuAgain.tick(.05f);
            check(menuAgain.top() != nullptr, "Title menu vanished");
            if (frame == 60)
                menuAgain.resize(320, 720);
            if (frame == 120)
                menuAgain.resize(960, 480);
            if (frame == 180)
                menuAgain.resize(320, 480);
            auto* runtime = menuAgain.top();
            auto logo = runtime->find(runtime->root(), "titleLogo");
            check(logo != 0, "Original logo absent");
            auto bounds = runtime->node(logo).bounds;
            check(std::abs(bounds.x - (runtime->width() - 320) * .5f) < 1 &&
                      std::abs(bounds.y - (runtime->height() - 480) * .5f) < 1,
                  "Title origin offset");

            if (frame % 10 == 0) {
                auto& image = menuAgain.render();
                check(image.width == int(runtime->width()) &&
                          image.height == int(runtime->height()) &&
                          image.pixels.size() == size_t(image.width) * image.height,
                      "Invalid title framebuffer");
            }
        }
    }
    std::cout << "Three original menu startups and 18 seconds per launch passed\n";
}
