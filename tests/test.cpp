#include "game/GameplayContext.h"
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
    b.resize(2);
    bool rejected = false;
    try {
        game::LevelData::parse(b);
    } catch (const std::runtime_error &) {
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
    } catch (const std::runtime_error &) {
        rejected = true;
    }
    check(rejected);
    std::cout << "Pass 1 behavior checks passed\n";
}
