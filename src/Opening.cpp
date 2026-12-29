#include "Popups.hpp"
#include <Geode/binding/GJRewardItem.hpp>
#include <Geode/binding/GJRewardObject.hpp>
#include <Geode/binding/RewardUnlockLayer.hpp>

using namespace geode::prelude;

// Plays the game's own chest opening with made-up rewards.
// The reward item only describes what to show. It is never handed to
// GameStatsManager or GameManager, so nothing is added to the save.

static SpecialRewardItem currencyType(std::string const& key) {
    if (key == "diamonds") return SpecialRewardItem::Diamonds;
    if (key == "keys") return SpecialRewardItem::BonusKey;
    if (key == "goldkeys") return SpecialRewardItem::GoldKey;
    if (key == "fire") return SpecialRewardItem::FireShard;
    if (key == "ice") return SpecialRewardItem::IceShard;
    if (key == "poison") return SpecialRewardItem::PoisonShard;
    if (key == "shadow") return SpecialRewardItem::ShadowShard;
    if (key == "lava") return SpecialRewardItem::LavaShard;
    if (key == "earth") return SpecialRewardItem::EarthShard;
    if (key == "blood") return SpecialRewardItem::BloodShard;
    if (key == "metal") return SpecialRewardItem::MetalShard;
    if (key == "light") return SpecialRewardItem::LightShard;
    if (key == "soul") return SpecialRewardItem::SoulShard;
    return SpecialRewardItem::Orbs;
}

void openChest(Chest const& chest) {
    if (chest.rewards.empty()) {
        FLAlertLayer::create("Empty chest", "Press Edit and add a reward first.", "OK")->show();
        return;
    }

    // two entries of the same currency become one, like in real chests
    std::vector<Reward> merged;
    for (auto const& reward : chest.rewards) {
        bool currency = kinds()[reward.kind].group == Group::Currency;
        auto same = std::find_if(merged.begin(), merged.end(), [&](Reward const& other) {
            return other.kind == reward.kind && (currency || other.value == reward.value);
        });
        if (same == merged.end()) merged.push_back(reward);
        else if (currency) same->value += reward.value;
    }

    auto objects = CCArray::create();
    for (auto const& reward : merged) {
        auto const& kind = kinds()[reward.kind];
        auto object = kind.group == Group::Currency
            ? GJRewardObject::create(currencyType(kind.key), reward.value, 0)
            : GJRewardObject::createItemUnlock(static_cast<UnlockType>(kind.unlockType), reward.value);
        if (object) objects->addObject(object);
    }

    int type = styleChestType(chest.style);
    auto item = GJRewardItem::createWithObjects(static_cast<GJRewardType>(type), objects);
    auto layer = RewardUnlockLayer::create(type, nullptr);
    if (!item || !layer) return;
    layer->showCollectReward(item);
    layer->show();
}
