#include "MenuOverlay.hpp"
#include "ModState.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>

using namespace geode::prelude;

MenuOverlay* MenuOverlay::create() {
    auto ret = new MenuOverlay();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool MenuOverlay::init() {
    if (!CCLayer::init()) return false;

    auto winSize = CCDirector::sharedDirector()->getWinSize();
    auto& state = ModState::get();

    // Ensure initial positions fit current viewport
    if (state.buttonPos.x <= 0.f || state.buttonPos.y <= 0.f) {
        state.buttonPos = { 45.f, winSize.height * 0.5f };
    }
    if (state.windowPos.x <= 0.f || state.windowPos.y <= 0.f) {
        state.windowPos = { winSize.width * 0.5f, winSize.height * 0.5f };
    }

    // 1. Movable Floating Toggle Button
    m_toggleBtn = CCNode::create();
    m_toggleBtn->setContentSize({ 44.f, 44.f });
    m_toggleBtn->setAnchorPoint({ 0.5f, 0.5f });
    m_toggleBtn->setPosition(state.buttonPos);

    auto btnBg = CCDrawNode::create();
    btnBg->drawDot({ 22.f, 22.f }, 21.f, { 0.07f, 0.07f, 0.13f, 0.94f });
    btnBg->drawCircle({ 22.f, 22.f }, 21.f, 0.f, 32, false, 1.5f, { 0.62f, 0.25f, 1.0f, 1.0f });
    m_toggleBtn->addChild(btnBg);

    auto btnText = CCLabelBMFont::create("VM", "goldFont.fnt");
    btnText->setScale(0.55f);
    btnText->setPosition({ 22.f, 23.f });
    m_toggleBtn->addChild(btnText);
    this->addChild(m_toggleBtn, 100);

    // 2. Top-Left Live HUD Labels + Cheat Indicator Circle
    float hudX = 12.f;
    float hudY = winSize.height - 14.f;

    m_cheatDot = CCDrawNode::create();
    m_cheatDot->setPosition({ hudX + 5.f, hudY - 4.f });
    this->addChild(m_cheatDot, 90);

    m_fpsLabel = CCLabelBMFont::create("FPS: 60", "bigFont.fnt");
    m_fpsLabel->setAnchorPoint({ 0.f, 1.f });
    m_fpsLabel->setScale(0.32f);
    m_fpsLabel->setPosition({ hudX + 16.f, hudY });
    this->addChild(m_fpsLabel, 90);

    m_cpsLabel = CCLabelBMFont::create("CPS: 0", "bigFont.fnt");
    m_cpsLabel->setAnchorPoint({ 0.f, 1.f });
    m_cpsLabel->setScale(0.32f);
    m_cpsLabel->setPosition({ hudX, hudY - 14.f });
    this->addChild(m_cpsLabel, 90);

    m_accLabel = CCLabelBMFont::create("Noclip Acc: 100.00%", "bigFont.fnt");
    m_accLabel->setAnchorPoint({ 0.f, 1.f });
    m_accLabel->setScale(0.32f);
    m_accLabel->setPosition({ hudX, hudY - 28.f });
    this->addChild(m_accLabel, 90);

    m_deathsLabel = CCLabelBMFont::create("Noclip Deaths: 0", "bigFont.fnt");
    m_deathsLabel->setAnchorPoint({ 0.f, 1.f });
    m_deathsLabel->setScale(0.32f);
    m_deathsLabel->setPosition({ hudX, hudY - 42.f });
    this->addChild(m_deathsLabel, 90);

    // 3. Movable Mod Menu Panel
    buildPanel();
    clampPositionsToScreen();

    this->setTouchEnabled(true);
    this->setTouchMode(kCCTouchesOneByOne);
    this->setTouchPriority(-500);
    this->scheduleUpdate();
    applyFpsSetting();

    return true;
}

void MenuOverlay::buildPanel() {
    auto& state = ModState::get();

    constexpr float PANEL_W = 350.f;
    constexpr float PANEL_H = 250.f;

    m_panel = CCLayerColor::create({ 15, 15, 25, 242 }, PANEL_W, PANEL_H);
    m_panel->ignoreAnchorPointForPosition(false);
    m_panel->setAnchorPoint({ 0.5f, 0.5f });
    m_panel->setPosition(state.windowPos);
    m_panel->setVisible(state.menuOpen);

    // Panel Border
    auto border = CCDrawNode::create();
    CCPoint rect[4] = { { 0.f, 0.f }, { PANEL_W, 0.f }, { PANEL_W, PANEL_H }, { 0.f, PANEL_H } };
    border->drawPolygon(rect, 4, { 0.f, 0.f, 0.f, 0.f }, 1.5f, { 0.62f, 0.25f, 1.0f, 1.0f });
    m_panel->addChild(border, 5);

    // Draggable Header Bar
    m_headerBar = CCNode::create();
    m_headerBar->setContentSize({ PANEL_W, 28.f });
    m_headerBar->setPosition({ 0.f, PANEL_H - 28.f });

    auto headerBg = CCLayerColor::create({ 42, 20, 74, 255 }, PANEL_W, 28.f);
    m_headerBar->addChild(headerBg);

    auto title = CCLabelBMFont::create("VantaMenu Kaiz x Faq v1 (Drag Both Ways)", "goldFont.fnt");
    title->setScale(0.42f);
    title->setPosition({ PANEL_W * 0.5f, 14.f });
    m_headerBar->addChild(title);
    m_panel->addChild(m_headerBar, 2);

    auto menu = CCMenu::create();
    menu->setPosition({ 0.f, 0.f });
    m_panel->addChild(menu, 3);

    auto addToggle = [&](const char* name, bool* target, float x, float y) {
        auto offSpr = ButtonSprite::create("OFF", 36, true, "bigFont.fnt", "GJ_button_06.png", 20.f, 0.42f);
        auto onSpr = ButtonSprite::create("ON", 36, true, "bigFont.fnt", "GJ_button_01.png", 20.f, 0.42f);

        auto toggler = CCMenuItemExt::createToggler(onSpr, offSpr, [target](CCMenuItemToggler* sender) {
            *target = !sender->isToggled();
        });
        toggler->toggle(*target);
        toggler->setPosition({ x, y });
        menu->addChild(toggler);

        auto lbl = CCLabelBMFont::create(name, "chatFont.fnt");
        lbl->setAnchorPoint({ 0.f, 0.5f });
        lbl->setScale(0.6f);
        lbl->setPosition({ x + 23.f, y });
        m_panel->addChild(lbl);
    };

    // Left Column: Gameplay & Visual Toggles
    addToggle("Noclip", &state.noclip, 24.f, 202.f);
    addToggle("No Orb Death", &state.noOrbDeath, 24.f, 176.f);
    addToggle("Unlock Icons", &state.unlockIcons, 24.f, 150.f);
    addToggle("Hitbox Trail", &state.hitboxTrail, 24.f, 124.f);
    addToggle("Cheat Circle", &state.cheatIndicator, 24.f, 98.f);

    // Right Column: HUD Labels & FPS Bypass
    addToggle("FPS Label", &state.showFpsLabel, 190.f, 202.f);
    addToggle("CPS Label", &state.showCpsLabel, 190.f, 176.f);
    addToggle("Noclip Acc", &state.showNoclipAccLabel, 190.f, 150.f);
    addToggle("Noclip Deaths", &state.showNoclipDeathsLabel, 190.f, 124.f);
    addToggle("FPS Bypass", &state.fpsBypassEnabled, 190.f, 98.f);

    auto addStepper = [&](float x, float y, CCLabelBMFont** outLbl, auto onMinus, auto onPlus) {
        auto minusSpr = ButtonSprite::create("-", 22, true, "bigFont.fnt", "GJ_button_06.png", 20.f, 0.48f);
        auto plusSpr = ButtonSprite::create("+", 22, true, "bigFont.fnt", "GJ_button_01.png", 20.f, 0.48f);

        auto minusBtn = CCMenuItemExt::createSpriteExtra(minusSpr, [this, onMinus](auto) {
            onMinus();
            refreshLabels();
        });
        minusBtn->setPosition({ x, y });
        menu->addChild(minusBtn);

        *outLbl = CCLabelBMFont::create("", "chatFont.fnt");
        (*outLbl)->setScale(0.52f);
        (*outLbl)->setPosition({ x + 54.f, y });
        m_panel->addChild(*outLbl);

        auto plusBtn = CCMenuItemExt::createSpriteExtra(plusSpr, [this, onPlus](auto) {
            onPlus();
            refreshLabels();
        });
        plusBtn->setPosition({ x + 108.f, y });
        menu->addChild(plusBtn);
    };

    // Row 1 Controls: Speed Changer & FPS Changer
    addStepper(22.f, 66.f, &m_speedValLabel,
        [&]() { state.speed = std::max(0.1f, std::round((state.speed - 0.1f) * 10.f) / 10.f); },
        [&]() { state.speed = std::min(5.0f, std::round((state.speed + 0.1f) * 10.f) / 10.f); }
    );

    addStepper(192.f, 66.f, &m_fpsValLabel,
        [&]() { state.targetFps = std::max(30, state.targetFps - 30); applyFpsSetting(); },
        [&]() { state.targetFps = std::min(360, state.targetFps + 30); applyFpsSetting(); }
    );

    // Row 2 Controls: Custom Respawn Time, BG Theme Cycle & Custom Image Picker
    addStepper(22.f, 30.f, &m_respawnValLabel,
        [&]() { state.respawnTime = std::max(0.0f, std::round((state.respawnTime - 0.1f) * 10.f) / 10.f); },
        [&]() { state.respawnTime = std::min(5.0f, std::round((state.respawnTime + 0.1f) * 10.f) / 10.f); }
    );

    m_themeValLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_themeValLabel->setScale(0.48f);
    m_themeValLabel->setPosition({ 245.f, 44.f });
    m_panel->addChild(m_themeValLabel);

    auto themeSpr = ButtonSprite::create("BG Theme", 62, true, "bigFont.fnt", "GJ_button_05.png", 20.f, 0.36f);
    auto themeBtn = CCMenuItemExt::createSpriteExtra(themeSpr, [this](auto) {
        cycleTheme();
        refreshLabels();
    });
    themeBtn->setPosition({ 214.f, 22.f });
    menu->addChild(themeBtn);

    auto imgSpr = ButtonSprite::create("Pick Img", 58, true, "bigFont.fnt", "GJ_button_02.png", 20.f, 0.36f);
    auto imgBtn = CCMenuItemExt::createSpriteExtra(imgSpr, [this](auto) {
        openCustomImagePicker();
    });
    imgBtn->setPosition({ 292.f, 22.f });
    menu->addChild(imgBtn);

    refreshLabels();
    this->addChild(m_panel, 101);
}

void MenuOverlay::refreshLabels() {
    auto& state = ModState::get();
    if (m_speedValLabel) m_speedValLabel->setString(fmt::format("Spd: {:.1f}x", state.speed).c_str());
    if (m_fpsValLabel) m_fpsValLabel->setString(fmt::format("FPS: {}", state.targetFps).c_str());
    if (m_respawnValLabel) m_respawnValLabel->setString(fmt::format("Resp: {:.1f}s", state.respawnTime).c_str());
    if (m_themeValLabel) {
        auto theme = Mod::get()->getSettingValue<std::string>("bg-theme");
        m_themeValLabel->setString(fmt::format("BG: {}", theme).c_str());
    }
}

void MenuOverlay::clampPositionsToScreen() {
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    auto& state = ModState::get();

    state.buttonPos.x = std::clamp(state.buttonPos.x, 24.f, winSize.width - 24.f);
    state.buttonPos.y = std::clamp(state.buttonPos.y, 24.f, winSize.height - 24.f);

    state.windowPos.x = std::clamp(state.windowPos.x, 175.f, std::max(175.f, winSize.width - 175.f));
    state.windowPos.y = std::clamp(state.windowPos.y, 125.f, std::max(125.f, winSize.height - 125.f));

    if (m_toggleBtn) m_toggleBtn->setPosition(state.buttonPos);
    if (m_panel) m_panel->setPosition(state.windowPos);
}

void MenuOverlay::applyFpsSetting() {
    auto& state = ModState::get();
    if (state.fpsBypassEnabled && state.targetFps > 0) {
        CCDirector::sharedDirector()->setAnimationInterval(1.0 / static_cast<double>(state.targetFps));
    } else {
        CCDirector::sharedDirector()->setAnimationInterval(1.0 / 60.0);
    }
}

void MenuOverlay::cycleTheme() {
    const std::vector<std::string> themes = {
        "None", "Summer", "Winter", "Spring", "Fire", "Galaxy", "Custom Image"
    };
    std::string cur = Mod::get()->getSettingValue<std::string>("bg-theme");
    size_t nextIdx = 1;
    for (size_t i = 0; i < themes.size(); ++i) {
        if (themes[i] == cur) {
            nextIdx = (i + 1) % themes.size();
            break;
        }
    }
    Mod::get()->setSettingValue<std::string>("bg-theme", themes[nextIdx]);
}

void MenuOverlay::openCustomImagePicker() {
    file::FilePickOptions options;
    options.filters.push_back({ "Images", { "*.png", "*.jpg", "*.jpeg" } });
    file::pick(file::PickMode::OpenFile, options).listen([this](Result<std::filesystem::path>* res) {
        if (res && res->isOk()) {
            auto path = res->unwrap();
            Mod::get()->setSettingValue<std::filesystem::path>("custom-bg-image", path);
            Mod::get()->setSettingValue<std::string>("bg-theme", std::string("Custom Image"));
            refreshLabels();
            FLAlertLayer::create("Custom Background", "Custom background image selected! Open or re-enter Main Menu to see it.", "OK")->show();
        }
    });
}

void MenuOverlay::togglePanel() {
    auto& state = ModState::get();
    state.menuOpen = !state.menuOpen;
    if (m_panel) {
        m_panel->setVisible(state.menuOpen);
    }
}

void MenuOverlay::update(float dt) {
    auto& state = ModState::get();

    // Geode Setting: Hide Menu Both Ways
    bool hideBothWays = Mod::get()->getSettingValue<bool>("hide-menu-both-ways");
    if (hideBothWays) {
        if (m_toggleBtn) m_toggleBtn->setVisible(false);
        if (m_panel) m_panel->setVisible(false);
    } else {
        if (m_toggleBtn) m_toggleBtn->setVisible(true);
        if (m_panel) m_panel->setVisible(state.menuOpen);
    }

    // Smooth FPS reading
    if (dt > 0.0001f) {
        float instantFps = 1.0f / dt;
        state.currentFps = state.currentFps * 0.9f + instantFps * 0.1f;
    }

    // Rolling 1-second CPS window
    using namespace std::chrono;
    double now = duration<double>(steady_clock::now().time_since_epoch()).count();
    while (!state.clickTimestamps.empty() && (now - state.clickTimestamps.front()) > 1.0) {
        state.clickTimestamps.pop_front();
    }
    state.currentCps = static_cast<int>(state.clickTimestamps.size());

    bool inLevel = PlayLayer::get() != nullptr;

    if (m_fpsLabel) {
        m_fpsLabel->setVisible(state.showFpsLabel);
        if (state.showFpsLabel) {
            m_fpsLabel->setString(fmt::format("FPS: {}", static_cast<int>(state.currentFps + 0.5f)).c_str());
        }
    }

    if (m_cpsLabel) {
        m_cpsLabel->setVisible(state.showCpsLabel);
        if (state.showCpsLabel) {
            m_cpsLabel->setString(fmt::format("CPS: {}", state.currentCps).c_str());
        }
    }

    if (m_accLabel) {
        bool showAcc = state.showNoclipAccLabel && inLevel;
        m_accLabel->setVisible(showAcc);
        if (showAcc) {
            m_accLabel->setString(fmt::format("Noclip Acc: {:.2f}%", state.getNoclipAccuracy()).c_str());
        }
    }

    if (m_deathsLabel) {
        bool showDeaths = state.showNoclipDeathsLabel && inLevel;
        m_deathsLabel->setVisible(showDeaths);
        if (showDeaths) {
            m_deathsLabel->setString(fmt::format("Noclip Deaths: {}", state.noclipDeaths).c_str());
        }
    }

    if (m_cheatDot) {
        m_cheatDot->setVisible(state.cheatIndicator);
        if (state.cheatIndicator) {
            m_cheatDot->clear();
            ccColor4F dotColor = state.isCheating()
                ? ccColor4F{ 1.0f, 0.18f, 0.18f, 1.0f }
                : ccColor4F{ 0.18f, 1.0f, 0.35f, 1.0f };
            m_cheatDot->drawDot({ 0.f, 0.f }, 5.5f, dotColor);
            m_cheatDot->drawCircle({ 0.f, 0.f }, 5.5f, 0.f, 16, false, 1.f, { 1.f, 1.f, 1.f, 0.85f });
        }
    }
}

bool MenuOverlay::ccTouchBegan(CCTouch* touch, CCEvent* event) {
    if (Mod::get()->getSettingValue<bool>("hide-menu-both-ways")) return false;

    auto loc = this->convertTouchToNodeSpace(touch);
    m_touchStartPos = loc;
    m_hasMoved = false;
    m_dragTarget = DragTarget::None;

    // Way 1: Floating toggle button
    if (m_toggleBtn && m_toggleBtn->isVisible()) {
        if (m_toggleBtn->boundingBox().containsPoint(loc)) {
            m_dragTarget = DragTarget::Button;
            m_nodeStartPos = m_toggleBtn->getPosition();
            return true;
        }
    }

    // Way 2: Mod menu panel (header bar or outer edge drag)
    if (m_panel && m_panel->isVisible()) {
        if (m_panel->boundingBox().containsPoint(loc)) {
            auto localInPanel = m_panel->convertToNodeSpace(loc);
            if (localInPanel.y >= 218.f) {
                m_dragTarget = DragTarget::Panel;
                m_nodeStartPos = m_panel->getPosition();
                return true;
            }
        }
    }

    return false;
}

void MenuOverlay::ccTouchMoved(CCTouch* touch, CCEvent* event) {
    if (m_dragTarget == DragTarget::None) return;

    auto loc = this->convertTouchToNodeSpace(touch);
    auto delta = loc - m_touchStartPos;
    if (delta.getLength() > 6.0f) {
        m_hasMoved = true;
    }

    auto& state = ModState::get();
    if (m_dragTarget == DragTarget::Button) {
        state.buttonPos = m_nodeStartPos + delta;
        clampPositionsToScreen();
    } else if (m_dragTarget == DragTarget::Panel) {
        state.windowPos = m_nodeStartPos + delta;
        clampPositionsToScreen();
    }
}

void MenuOverlay::ccTouchEnded(CCTouch* touch, CCEvent* event) {
    if (m_dragTarget == DragTarget::Button && !m_hasMoved) {
        togglePanel();
    }
    m_dragTarget = DragTarget::None;
}

void MenuOverlay::ccTouchCancelled(CCTouch* touch, CCEvent* event) {
    m_dragTarget = DragTarget::None;
}
