#include "Popups.hpp"
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/GJChestSprite.hpp>
#include <Geode/binding/GJItemIcon.hpp>

using namespace geode::prelude;

static void fit(CCNode* node, float size) {
    auto s = node->getContentSize();
    float biggest = std::max(s.width, s.height);
    // some game sprites report no size; assume about 100 units then
    node->setScale(size / (biggest > 0.f ? biggest : 100.f));
}

std::string rewardText(Reward const& r) {
    auto const& k = kinds()[r.kind];
    if (k.group == Group::Currency) return fmt::format("{} {}", r.value, k.name);
    return fmt::format("{} #{}", k.name, r.value);
}

CCNode* rewardIcon(Reward const& r, float size) {
    auto const& k = kinds()[r.kind];
    CCNode* node = nullptr;

    if (k.group == Group::Currency) {
        std::string key = k.key;
        char const* frame = nullptr;
        if (key == "orbs") frame = "currencyOrbIcon_001.png";
        else if (key == "diamonds") frame = "GJ_bigDiamond_001.png";
        else if (key == "keys") frame = "GJ_bigKey_001.png";
        else if (key == "goldkeys") frame = "GJ_bigGoldKey_001.png";

        if (frame) node = CCSprite::createWithSpriteFrameName(frame);
        // shards: a short text tag
        if (!node) node = CCLabelBMFont::create(std::string(k.name).substr(0, 3).c_str(), "goldFont.fnt");
    }
    else {
        node = GJItemIcon::createBrowserItem(static_cast<UnlockType>(k.unlockType), r.value);
    }

    if (!node) node = CCLabelBMFont::create("?", "bigFont.fnt");
    fit(node, size);
    return node;
}

// ---------------------------------------------------------------- base

bool ChestPopup::setup(float width, float height, char const* title) {
    if (!Popup::init(width, height)) return false;
    this->setTitle(title);

    m_ui = CCMenu::create();
    m_ui->setPosition({0.f, 0.f});
    m_ui->setContentSize({width, height});
    m_mainLayer->addChild(m_ui, 101);
    return true;
}

void ChestPopup::rebuild() {
    m_ui->removeAllChildren();
    this->build();
}

void ChestPopup::refresh() {
    geode::queueInMainThread([self = Ref(this)] {
        if (self->getParent()) self->rebuild();
    });
}

CCLabelBMFont* ChestPopup::label(
    std::string const& text, float x, float y, float scale, float maxWidth, char const* font
) {
    auto node = CCLabelBMFont::create(text.c_str(), font);
    node->setScale(scale);
    if (maxWidth > 0.f) node->limitLabelWidth(maxWidth, scale, .1f);
    node->setPosition({x, y});
    m_ui->addChild(node);
    return node;
}

void ChestPopup::textButton(char const* text, float x, float y, float scale, geode::Function<void()> action) {
    auto sprite = ButtonSprite::create(text);
    sprite->setScale(scale);
    auto button = CCMenuItemExt::createSpriteExtra(
        sprite, [action = std::move(action)](auto) mutable { action(); }
    );
    button->setPosition({x, y});
    m_ui->addChild(button);
}

void ChestPopup::iconButton(
    char const* frame, float x, float y, float scale, bool flip, geode::Function<void()> action
) {
    auto sprite = CCSprite::createWithSpriteFrameName(frame);
    sprite->setScale(scale);
    sprite->setFlipX(flip);
    auto button = CCMenuItemExt::createSpriteExtra(
        sprite, [action = std::move(action)](auto) mutable { action(); }
    );
    button->setPosition({x, y});
    m_ui->addChild(button);
}

// ---------------------------------------------------------------- chest list

ChestListPopup* ChestListPopup::create() {
    auto ret = new ChestListPopup();
    if (ret->initList()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool ChestListPopup::initList() {
    if (!this->setup(380.f, 260.f, "My Chests")) return false;
    this->build();
    return true;
}

void ChestListPopup::build() {
    auto chests = loadChests();
    constexpr int PER_PAGE = 4;
    int count = static_cast<int>(chests.size());
    int pages = std::max(1, (count + PER_PAGE - 1) / PER_PAGE);
    m_page = std::clamp(m_page, 0, pages - 1);

    if (chests.empty()) this->label("No chests yet", 190.f, 140.f, .5f);

    for (int row = 0; row < PER_PAGE; row++) {
        int i = m_page * PER_PAGE + row;
        if (i >= count) break;
        float y = 200.f - row * 38.f;

        auto sprite = GJChestSprite::create(styleChestType(chests[i].style));
        sprite->switchToState(ChestSpriteState::Closed, true);
        fit(sprite, 34.f);
        sprite->setPosition({40.f, y});
        m_ui->addChild(sprite);

        this->label(chests[i].name, 135.f, y, .5f, 130.f);

        this->textButton("Open", 240.f, y, .6f, [chest = chests[i]] {
            ChestOpenPopup::create(chest)->show();
        });
        this->textButton("Edit", 295.f, y, .6f, [this, i] {
            ChestEditPopup::create(this, i)->show();
        });
        this->iconButton("GJ_trashBtn_001.png", 345.f, y, .55f, false, [this, i] {
            geode::createQuickPopup(
                "Delete chest", "Delete this chest?", "Cancel", "Delete",
                [self = Ref(this), i](auto, bool yes) {
                    if (!yes) return;
                    auto list = loadChests();
                    if (i < static_cast<int>(list.size())) list.erase(list.begin() + i);
                    saveChests(list);
                    self->reload();
                }
            );
        });
    }

    if (pages > 1) {
        this->iconButton("GJ_arrow_01_001.png", 40.f, 30.f, .5f, false, [this] { m_page--; this->refresh(); });
        this->iconButton("GJ_arrow_01_001.png", 340.f, 30.f, .5f, true, [this] { m_page++; this->refresh(); });
    }
    this->textButton("New Chest", 190.f, 30.f, .8f, [this] {
        ChestEditPopup::create(this, -1)->show();
    });
}

// ---------------------------------------------------------------- editor

ChestEditPopup* ChestEditPopup::create(ChestListPopup* list, int index) {
    auto ret = new ChestEditPopup();
    if (ret->initEditor(list, index)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool ChestEditPopup::initEditor(ChestListPopup* list, int index) {
    m_list = list;
    m_index = index;
    if (index >= 0) {
        auto chests = loadChests();
        if (index < static_cast<int>(chests.size())) m_chest = chests[index];
    }
    if (!this->setup(420.f, 280.f, "Edit Chest")) return false;
    this->build();
    return true;
}

void ChestEditPopup::build() {
    auto name = TextInput::create(200.f, "Chest name");
    name->setCommonFilter(CommonFilter::Name);
    name->setMaxCharCount(20);
    name->setString(m_chest.name);
    name->setCallback([this](std::string const& text) { m_chest.name = text; });
    name->setPosition({210.f, 232.f});
    m_ui->addChild(name);

    // left side: chest look
    auto sprite = GJChestSprite::create(styleChestType(m_chest.style));
    sprite->switchToState(ChestSpriteState::Closed, true);
    fit(sprite, 70.f);
    sprite->setPosition({75.f, 165.f});
    m_ui->addChild(sprite);
    this->label(styleName(m_chest.style), 75.f, 115.f, .45f);

    this->iconButton("GJ_arrow_01_001.png", 22.f, 165.f, .45f, false, [this] {
        m_chest.style = (m_chest.style + STYLE_COUNT - 1) % STYLE_COUNT;
        this->refresh();
    });
    this->iconButton("GJ_arrow_01_001.png", 128.f, 165.f, .45f, true, [this] {
        m_chest.style = (m_chest.style + 1) % STYLE_COUNT;
        this->refresh();
    });

    // right side: what's inside
    constexpr int PER_PAGE = 4;
    int count = static_cast<int>(m_chest.rewards.size());
    int pages = std::max(1, (count + PER_PAGE - 1) / PER_PAGE);
    m_page = std::clamp(m_page, 0, pages - 1);

    if (count == 0) this->label("Empty - add something below", 270.f, 155.f, .35f);

    for (int row = 0; row < PER_PAGE; row++) {
        int i = m_page * PER_PAGE + row;
        if (i >= count) break;
        float y = 196.f - row * 29.f;

        auto icon = rewardIcon(m_chest.rewards[i], 24.f);
        icon->setPosition({170.f, y});
        m_ui->addChild(icon);
        this->label(rewardText(m_chest.rewards[i]), 275.f, y, .4f, 170.f);

        this->iconButton("GJ_trashBtn_001.png", 390.f, y, .45f, false, [this, i] {
            m_chest.rewards.erase(m_chest.rewards.begin() + i);
            this->refresh();
        });
    }

    if (pages > 1) {
        this->iconButton("GJ_arrow_01_001.png", 250.f, 87.f, .3f, false, [this] { m_page--; this->refresh(); });
        this->label(fmt::format("{}/{}", m_page + 1, pages), 275.f, 87.f, .35f);
        this->iconButton("GJ_arrow_01_001.png", 300.f, 87.f, .3f, true, [this] { m_page++; this->refresh(); });
    }

    // add a reward
    auto const& kind = kinds()[m_addKind];
    this->iconButton("GJ_arrow_01_001.png", 25.f, 60.f, .4f, false, [this] { this->changeKind(-1); });
    this->label(kind.name, 95.f, 60.f, .45f, 100.f, "goldFont.fnt");
    this->iconButton("GJ_arrow_01_001.png", 165.f, 60.f, .4f, true, [this] { this->changeKind(1); });

    bool isAmount = kind.group == Group::Currency;
    this->label(
        isAmount ? "Amount" : fmt::format("ID {}-{}", minValue(kind), maxValue(kind)),
        240.f, 80.f, .3f
    );
    auto value = TextInput::create(90.f, "0");
    value->setCommonFilter(CommonFilter::Uint);
    value->setMaxCharCount(7);
    value->setString(m_addValue);
    value->setCallback([this](std::string const& text) { m_addValue = text; });
    value->setScale(.8f);
    value->setPosition({240.f, 60.f});
    m_ui->addChild(value);

    this->textButton("Add", 330.f, 60.f, .7f, [this] { this->addReward(); });
    this->textButton("Save", 210.f, 24.f, .8f, [this] { this->save(); });
}

void ChestEditPopup::changeKind(int step) {
    int total = static_cast<int>(kinds().size());
    m_addKind = (m_addKind + step + total) % total;
    m_addValue = kinds()[m_addKind].group == Group::Currency ? "100" : "1";
    this->refresh();
}

void ChestEditPopup::addReward() {
    if (static_cast<int>(m_chest.rewards.size()) >= MAX_REWARDS) {
        FLAlertLayer::create("Chest full", "A chest holds up to 12 rewards.", "OK")->show();
        return;
    }
    auto const& kind = kinds()[m_addKind];
    int value = geode::utils::numFromString<int>(m_addValue).unwrapOr(-1);
    if (value < minValue(kind) || value > maxValue(kind)) {
        FLAlertLayer::create(
            "Wrong number",
            fmt::format("Type a number from {} to {}.", minValue(kind), maxValue(kind)),
            "OK"
        )->show();
        return;
    }
    m_chest.rewards.push_back({m_addKind, value});
    m_page = MAX_REWARDS; // jump to the last page
    this->refresh();
}

void ChestEditPopup::save() {
    if (m_chest.name.empty()) m_chest.name = "My Chest";
    auto chests = loadChests();
    if (m_index >= 0 && m_index < static_cast<int>(chests.size())) chests[m_index] = m_chest;
    else chests.push_back(m_chest);
    saveChests(chests);
    m_list->reload();
    this->onClose(nullptr);
}

// ---------------------------------------------------------------- opening

ChestOpenPopup* ChestOpenPopup::create(Chest const& chest) {
    auto ret = new ChestOpenPopup();
    if (ret->initOpener(chest)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool ChestOpenPopup::initOpener(Chest const& chest) {
    m_chest = chest;
    if (!this->setup(380.f, 260.f, m_chest.name.c_str())) return false;
    this->build();
    return true;
}

void ChestOpenPopup::build() {
    m_sprite = nullptr;

    if (!m_opened) {
        m_sprite = GJChestSprite::create(styleChestType(m_chest.style));
        m_sprite->switchToState(ChestSpriteState::Closed, false);
        fit(m_sprite, 110.f);
        m_sprite->setPosition({190.f, 140.f});
        m_ui->addChild(m_sprite);
        this->textButton("Open (Free)", 190.f, 40.f, .8f, [this] { this->open(); });
        return;
    }

    int count = static_cast<int>(m_chest.rewards.size());
    if (count == 0) this->label("The chest was empty!", 190.f, 140.f, .55f);

    for (int i = 0; i < count; i++) {
        float x = 70.f + (i % 4) * 80.f;
        float y = 195.f - (i / 4) * 55.f;
        auto icon = rewardIcon(m_chest.rewards[i], 32.f);
        float target = icon->getScale();
        icon->setPosition({x, y});
        icon->setScale(0.f);
        icon->runAction(CCSequence::create(
            CCDelayTime::create(i * .08f),
            CCEaseBackOut::create(CCScaleTo::create(.3f, target)),
            nullptr
        ));
        m_ui->addChild(icon);
        this->label(rewardText(m_chest.rewards[i]), x, y - 25.f, .3f, 74.f);
    }

    this->label("Just for show - nothing is added to your save", 190.f, 48.f, .3f);
    this->textButton("Again", 190.f, 22.f, .6f, [this] {
        m_opened = false;
        m_opening = false;
        this->refresh();
    });
}

void ChestOpenPopup::open() {
    if (m_opening || !m_sprite) return;
    m_opening = true;

    m_sprite->switchToState(ChestSpriteState::Opening, false);
    auto shake = CCSequence::create(
        CCRotateTo::create(.05f, -8.f),
        CCRotateTo::create(.1f, 8.f),
        CCRotateTo::create(.05f, 0.f),
        nullptr
    );
    m_sprite->runAction(CCRepeat::create(shake, 4));
    FMODAudioEngine::sharedEngine()->playEffect("chestOpen01.ogg");
    this->scheduleOnce(schedule_selector(ChestOpenPopup::finishOpening), .85f);
}

void ChestOpenPopup::finishOpening(float) {
    m_opened = true;
    this->rebuild();
}
