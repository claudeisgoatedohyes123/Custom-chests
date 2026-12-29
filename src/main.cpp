#include <Geode/Geode.hpp>
#include <Geode/modify/SecretRewardsLayer.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include "Popups.hpp"

using namespace geode::prelude;

// Adds the "My Chests" button to the Treasure Room.
class $modify(CustomChestsLayer, SecretRewardsLayer) {
    bool init(bool fromShop) {
        if (!SecretRewardsLayer::init(fromShop)) return false;

        auto sprite = ButtonSprite::create("My Chests");
        sprite->setScale(.55f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(CustomChestsLayer::onMyChests)
        );
        button->setID("my-chests-button"_spr);

        auto menu = CCMenu::create();
        menu->setID("custom-chests-menu"_spr);
        menu->setPosition({50.f, 25.f});
        menu->addChild(button);
        this->addChild(menu, 50);
        return true;
    }

    void onMyChests(CCObject*) {
        ChestListPopup::create()->show();
    }
};
