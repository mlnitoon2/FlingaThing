#pragma once
#include <filesystem>
#include <array>
#include <set>
#include <string>

namespace game {
    struct PlayerProgress {
        int stars = 0, character = 1, world = 0, lastFed = 1, fruit = 0;
        bool first = true, music = true, sound = true;
        std::set<std::string> owned;
        std::array<int, 5> hunger{};
        bool feed(int index);
        void addFruit(int count);
        bool owns(const std::string& name) const;
        bool buy(const std::string& name, int price);
        bool load(const std::filesystem::path& path);
        void save(const std::filesystem::path& path) const;
    };
} // namespace game
