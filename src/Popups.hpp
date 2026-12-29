#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/binding/GJChestSprite.hpp>
#include "Chest.hpp"

// Base popup: one menu that is emptied and rebuilt whenever something changes.
class ChestPopup : public geode::Popup {
protected:
    cocos2d::CCMenu* m_ui = nullptr;

    bool setup(float width, float height, char const* title);
    virtual void build() = 0;
    void rebuild();
    void refresh(); // rebuild on the next frame, safe to call from a button

    cocos2d::CCLabelBMFont* label(
        std::string const& text, float x, float y, float scale = .5f,
        float maxWidth = 0.f, char const* font = "bigFont.fnt"
    );
    void textButton(char const* text, float x, float y, float scale, geode::Function<void()> action);
    void iconButton(char const* frame, float x, float y, float scale, bool flip, geode::Function<void()> action);
};

class ChestListPopup : public ChestPopup {
    int m_page = 0;
    bool initList();
    void build() override;
public:
    static ChestListPopup* create();
    void reload() { this->refresh(); }
};

class ChestEditPopup : public ChestPopup {
    Chest m_chest;
    int m_index = -1; // -1 = new chest
    int m_page = 0;
    int m_addKind = 0;
    std::string m_addValue = "100";
    geode::Ref<ChestListPopup> m_list;

    bool initEditor(ChestListPopup* list, int index);
    void build() override;
    void changeKind(int step);
    void addReward();
    void save();
public:
    static ChestEditPopup* create(ChestListPopup* list, int index);
};

class ChestOpenPopup : public ChestPopup {
    Chest m_chest;
    int m_page = 0;
    bool m_opening = false;
    bool m_opened = false;
    GJChestSprite* m_sprite = nullptr;

    bool initOpener(Chest const& chest);
    void build() override;
    void open();
    void finishOpening(float);
public:
    static ChestOpenPopup* create(Chest const& chest);
};

// Picture of a reward, scaled to fit a square of the given size.
cocos2d::CCNode* rewardIcon(Reward const& r, float size);
std::string rewardText(Reward const& r);
