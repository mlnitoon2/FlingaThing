#include "game/GameplayContext.h"
#include "game/PlayerProgress.h"
#include <filesystem>
#include <fstream>
#include "game/LevelData.h"
#include "game/SpriteAnimation.h"
#include <cstring>
#include <stdexcept>
#include <vector>
#include <string>
#include <iostream>

void check(bool value) {
    if (!value)
        throw std::runtime_error("test failed");
}

int main() {
    game::GameplayContext g(7);
    check(g.shots() == 10 && g.bubbles().size() == 16);
    check(!g.fling({0, 2}) && g.shots() == 10);
    for (int i = 0; i < 10; ++i) {
        check(g.fling({0, 90}));
        check(!g.fling({0, 90}));
        for (int f = 0; f < 900 && g.player().flying; ++f)
            g.update(1.f / 60);
        check(!g.player().flying);
    }
    check(g.gameOver() && g.shots() == 0 && !g.fling({0, 90}));
    g.reset(7, 99);
    check(g.shots() == 15 && !g.gameOver());
    std::vector<std::uint8_t> b;
    for (std::string s : {"a", "bb", "ccc", "dddd"}) {
        b.push_back(s.size() + 1);
        b.insert(b.end(), 3, 0);
        b.insert(b.end(), s.begin(), s.end());
        b.push_back(0);
        while (b.size() % 4)
            b.push_back(0);
    }
    auto l = game::LevelData::parse(b);
    check(l.music == "a" && l.stars == "dddd");
    auto putLevel = [&](uint32_t v) {
        for (int i = 0; i < 4; ++i)
            b.push_back((v >> (8 * i)) & 255);
    };
    auto floatLevel = [&](float v) {
        uint32_t bits;
        std::memcpy(&bits, &v, 4);
        putLevel(bits);
    };
    putLevel(1);
    floatLevel(100);
    floatLevel(150);
    putLevel(1);
    putLevel(1);
    for (float v : {160.f, 210.f, 0.f, 0.f, 1.5f})
        floatLevel(v);
    putLevel(0);
    putLevel(0);
    for (int i = 0; i < 11; ++i)
        putLevel(i);
    auto world = game::LevelData::parse(b);
    check(world.patterns.size() == 1 && world.patterns[0][0].scale == 1.5f &&
          world.tailWords[10] == 10);
    g.setLevelData(world);
    g.reset(7);
    check(g.bubbles().size() == 2 && g.bubbles()[0].position.x == 160);
    // A descending player can latch to a platform, then launch without spending a shot.
    game::LevelData climb;
    climb.patterns = {{{250, 100, 0, 0, 1, 0}}};
    climb.points = {{160, 200}};
    g.setLevelData(climb);
    g.reset(9);
    check(g.platformAvailable() && g.fling({0, 80}) && g.shots() == 9);
    for (int i = 0; i < 500 && g.player().flying; ++i)
        g.update(1.f / 120);
    check(g.player().climbing && g.shots() == 9);
    check(g.fling({0, 60}) && g.shots() == 9 && !g.platformAvailable());
    b.resize(2);
    bool rejected = false;
    try {
        game::LevelData::parse(b);
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    check(rejected);
    std::vector<std::uint8_t> anim;
    auto put = [&](std::uint32_t v) {
        for (int i = 0; i < 4; ++i)
            anim.push_back((v >> (8 * i)) & 255);
    };
    auto fp = [&](float f) {
        std::uint32_t v;
        std::memcpy(&v, &f, 4);
        put(v);
    };
    put(1);
    put(1);
    put(2);
    for (float a : {.1f, 0.f, 0.f, 150.f, 150.f, .1f, 150.f, 0.f, 300.f, 150.f})
        fp(a);
    auto groups = game::parseSpriteAnimations(anim);
    check(groups.size() == 1 && groups[0].frames.size() == 2 &&
          groups[0].frameAt(.15f, true).left == 150.f);
    check(groups[0].frameAt(.25f, true).left == 0.f &&
          groups[0].frameAt(.25f, false).left == 150.f);
    anim.pop_back();
    rejected = false;
    try {
        game::parseSpriteAnimations(anim);
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    check(rejected);
    auto file = std::filesystem::temp_directory_path() / "fling-progress-test.txt";
    std::filesystem::remove(file);
    game::PlayerProgress progress;
    check(!progress.buy("dongle", 50) && progress.stars == 0);
    progress.stars = 100;
    check(progress.buy("dongle", 50) && progress.stars == 50);
    check(!progress.buy("dongle", 50) && !progress.buy("bad", -1));
    progress.addFruit(2);
    check(progress.feed(1) && progress.fruit == 1 && progress.stars == 51 &&
          progress.hunger[1] == 1);
    check(!progress.feed(-1));
    progress.character = 2;
    progress.first = false;
    progress.music = false;
    progress.save(file);
    game::PlayerProgress loaded;
    check(loaded.load(file) && loaded.owns("dongle") && loaded.hunger[1] == 1 &&
          loaded.fruit == 1 && loaded.stars == 51 && loaded.character == 2 && !loaded.first &&
          !loaded.music);
    {
        std::ofstream bad(file);
        bad << "FLING_PROGRESS 1\n-99 1 0 1 0 1 1 1 0\n";
    }
    check(!loaded.load(file) && loaded.stars == 51);
    {
        std::ofstream v1(file);
        v1 << "FLING_PROGRESS 1\n50 1 0 1 2 1 1 1 0\n";
    }
    check(loaded.load(file) && loaded.fruit == 2 && loaded.hunger[1] == 0);
    loaded.hunger[0] = 50;
    check(!loaded.feed(0) && loaded.fruit == 2);
    std::filesystem::remove(file);
    std::cout << "Pass 1 behavior checks passed\n";
}
