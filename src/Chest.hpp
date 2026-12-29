#pragma once
#include <Geode/Geode.hpp>
#include <Geode/binding/GameManager.hpp>
#include <string>
#include <vector>

// Data model: what a chest is, what can go in it, and saving the chest list.
// Rewards are cosmetic only: nothing here ever touches the player's stats or unlocks.

enum class Group { Currency, Icon, Color };

struct Kind {
    char const* key;    // saved to disk, never rename
    char const* name;   // shown in the menus
    Group group;
    int unlockType;     // icons and colors: the game's UnlockType number
    int fallbackMax;    // highest ID if the game can't tell us
};

inline std::vector<Kind> const& kinds() {
    static std::vector<Kind> const list = {
        {"orbs",     "Orbs",          Group::Currency, 0, 0},
        {"diamonds", "Diamonds",      Group::Currency, 0, 0},
        {"keys",     "Demon Keys",    Group::Currency, 0, 0},
        {"goldkeys", "Gold Keys",     Group::Currency, 0, 0},
        {"fire",     "Fire Shards",   Group::Currency, 0, 0},
        {"ice",      "Ice Shards",    Group::Currency, 0, 0},
        {"poison",   "Poison Shards", Group::Currency, 0, 0},
        {"shadow",   "Shadow Shards", Group::Currency, 0, 0},
        {"lava",     "Lava Shards",   Group::Currency, 0, 0},
        {"earth",    "Earth Shards",  Group::Currency, 0, 0},
        {"blood",    "Blood Shards",  Group::Currency, 0, 0},
        {"metal",    "Metal Shards",  Group::Currency, 0, 0},
        {"light",    "Light Shards",  Group::Currency, 0, 0},
        {"soul",     "Soul Shards",   Group::Currency, 0, 0},
        {"cube",     "Cube",          Group::Icon,  0x1, 485},
        {"ship",     "Ship",          Group::Icon,  0x4, 169},
        {"ball",     "Ball",          Group::Icon,  0x5, 118},
        {"ufo",      "UFO",           Group::Icon,  0x6, 149},
        {"wave",     "Wave",          Group::Icon,  0x7, 96},
        {"robot",    "Robot",         Group::Icon,  0x8, 68},
        {"spider",   "Spider",        Group::Icon,  0x9, 69},
        {"swing",    "Swing",         Group::Icon,  0xD, 43},
        {"jetpack",  "Jetpack",       Group::Icon,  0xE, 8},
        {"color1",   "Color 1",       Group::Color, 0x2, 106},
        {"color2",   "Color 2",       Group::Color, 0x3, 106},
        {"trail",    "Trail",         Group::Icon,  0xA, 7},
        {"death",    "Death Effect",  Group::Icon,  0xB, 20},
        {"shipfire", "Ship Fire",     Group::Icon,  0xF, 6},
        {"item",     "Item",          Group::Icon,  0xC, 20},
    };
    return list;
}

inline int kindIndex(std::string const& key) {
    auto const& list = kinds();
    for (int i = 0; i < static_cast<int>(list.size()); i++) {
        if (key == list[i].key) return i;
    }
    return 0;
}

// The seven Treasure Room chest looks (the game's chest type numbers 3 to 9).
constexpr int STYLE_COUNT = 7;
inline char const* styleName(int style) {
    static char const* names[STYLE_COUNT] = {
        "1 Key", "5 Keys", "10 Keys", "25 Keys", "50 Keys", "100 Keys", "Gold"
    };
    return names[style];
}
inline int styleChestType(int style) { return style + 3; }

constexpr int MAX_REWARDS = 12;

struct Reward {
    int kind = 0;
    int value = 1; // amount for currencies, ID for unlocks
};

struct Chest {
    std::string name = "My Chest";
    int style = 0;
    std::vector<Reward> rewards;
};

inline int minValue(Kind const& k) {
    return k.group == Group::Color ? 0 : 1;
}

inline int maxValue(Kind const& k) {
    if (k.group == Group::Currency) return 1000000;
    if (k.group == Group::Color) return k.fallbackMax;
    auto gm = GameManager::get();
    int count = gm->countForType(gm->unlockTypeToIconType(k.unlockType));
    return count > 0 ? count : k.fallbackMax;
}

inline std::vector<Chest> loadChests() {
    std::vector<Chest> chests;
    auto& save = geode::Mod::get()->getSaveContainer();
    if (!save.contains("chests")) return chests;

    auto const& arr = save["chests"];
    for (size_t i = 0; i < arr.size(); i++) {
        auto const& data = arr[i];
        Chest chest;
        chest.name = data["name"].asString().unwrapOr("My Chest");
        chest.style = std::clamp<int>(data["style"].asInt().unwrapOr(0), 0, STYLE_COUNT - 1);
        auto const& rewards = data["rewards"];
        for (size_t j = 0; j < rewards.size() && j < MAX_REWARDS; j++) {
            Reward r;
            r.kind = kindIndex(rewards[j]["kind"].asString().unwrapOr("orbs"));
            r.value = static_cast<int>(rewards[j]["value"].asInt().unwrapOr(1));
            chest.rewards.push_back(r);
        }
        chests.push_back(chest);
    }
    return chests;
}

inline void saveChests(std::vector<Chest> const& chests) {
    auto arr = matjson::Value::array();
    for (auto const& chest : chests) {
        auto rewards = matjson::Value::array();
        for (auto const& r : chest.rewards) {
            auto data = matjson::Value::object();
            data["kind"] = kinds()[r.kind].key;
            data["value"] = r.value;
            rewards.push(data);
        }
        auto data = matjson::Value::object();
        data["name"] = chest.name;
        data["style"] = chest.style;
        data["rewards"] = rewards;
        arr.push(data);
    }
    geode::Mod::get()->getSaveContainer()["chests"] = arr;
}
