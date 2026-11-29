#include "game/PlayerProgress.h"
#include <fstream>
#include <stdexcept>
#include <system_error>
#include <algorithm>
#include <limits>

namespace game {
    void PlayerProgress::addFruit(int count) {
        if (count > 0)
            fruit += std::min(count, std::numeric_limits<int>::max() - fruit);
    }

    bool PlayerProgress::feed(int index) {
        if (index < 0 || index >= 5 || fruit <= 0 || hunger[index] >= 50 ||
            stars == std::numeric_limits<int>::max())
            return false;
        --fruit;
        ++hunger[index];
        ++stars;
        return true;
    }

    bool PlayerProgress::owns(const std::string& name) const {
        return owned.count(name) != 0;
    }

    bool PlayerProgress::buy(const std::string& name, int price) {
        if (name.empty() || name.size() > 128 ||
            name.find_first_not_of(
                "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-") !=
                std::string::npos ||
            price < 0 || stars < price || owns(name))
            return false;
        if (!owned.insert(name).second)
            return false;
        stars -= price;
        return true;
    }

    bool PlayerProgress::load(const std::filesystem::path& path) {
        std::ifstream in(path);
        if (!in)
            return false;
        PlayerProgress next;
        std::string magic, name;
        int version, count, firstValue, musicValue, soundValue;
        if (!(in >> magic >> version >> next.stars >> next.character >> next.world >>
              next.lastFed >> next.fruit >> firstValue >> musicValue >> soundValue >> count))
            return false;
        if (magic != "FLING_PROGRESS" || (version != 1 && version != 2) || next.stars < 0 ||
            next.fruit < 0 || next.character < 1 || next.character > 5 || next.world < 0 ||
            next.world > 2 || next.lastFed < 1 || next.lastFed > 5 || count < 0 || count > 128)
            return false;
        if ((firstValue != 0 && firstValue != 1) || (musicValue != 0 && musicValue != 1) ||
            (soundValue != 0 && soundValue != 1))
            return false;
        next.first = firstValue;
        next.music = musicValue;
        next.sound = soundValue;
        for (int i = 0; i < count; ++i) {
            if (!(in >> name) || name.size() > 128 ||
                name.find_first_not_of(
                    "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-") !=
                    std::string::npos ||
                !next.owned.insert(name).second)
                return false;
        }
        if (version == 2)
            for (auto& value : next.hunger)
                if (!(in >> value) || value < 0 || value > 50)
                    return false;
        if (in >> name)
            return false;
        *this = std::move(next);
        return true;
    }

    void PlayerProgress::save(const std::filesystem::path& path) const {
        if (!path.parent_path().empty())
            std::filesystem::create_directories(path.parent_path());
        auto tmp = path;
        tmp += ".tmp";
        {
            std::ofstream out(tmp, std::ios::trunc);
            out << "FLING_PROGRESS 2\n"
                << stars << ' ' << character << ' ' << world << ' ' << lastFed << ' ' << fruit
                << ' ' << first << ' ' << music << ' ' << sound << ' ' << owned.size() << '\n';
            for (const auto& name : owned)
                out << name << '\n';
            for (auto value : hunger)
                out << value << ' ';
            out << '\n';
            out.close();
            if (!out)
                throw std::runtime_error("Progress write failed");
        }
        std::filesystem::rename(tmp, path);
    }
} // namespace game
