#include "MenuOverlay.hpp"
#include "ModState.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>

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

    if (state.buttonPos.x <= 0.f || state.buttonPos.y <= 0.f) {
        state.buttonPos = ccp(45.f, winSize.height * 0.5f);
    }
    if (state.windowPos.x <= 0.f || state.windowPos.y <= 0.f) {
        state.windowPos = ccp(winSize.width * 0.5f, winSize.height * 0.5f);
    }

    // 1. Movable Floating Toggle Button
    m_toggleBtn = CCNode::create();
    m_toggleBtn->setContentSize({ 44.f, 44.f });
    m_toggleBtn->setAnchorPoint({ 0.5f, 0.5f });
    m_toggleBtn->setPosition(state.buttonPos);

    auto btnBg = CCDrawNode::create();
    btnBg->drawDot(ccp(22.f, 22.f), 21.f, { 0.07f, 0.07f, 0.13f, 0.94f });
    btnBg->drawCircle(ccp(22.f, 22.f), 21.f, { 0.62f, 0.25f, 1.0f, 1.0f }, 1.5f, { 0.62f, 0.25f, 1.0f, 1.0f }, 32);
    m_toggleBtn->addChild(btnBg);

    auto btnText = CCLabelBMFont::create("VM", "goldFont.fnt");
    btnText->setScale(0.55f);
    btnText->setPosition(ccp(22.f, 23.f));
    m_toggleBtn->addChild(btnText);
    this->addChild(m_toggleBtn, 100);

    // 2. Top-Left Live HUD Labels + Cheat Indicator Circle
    float hudX = 12.f;
    float hudY = winSize.height - 14.f;

    m_cheatDot = CCDrawNode::create();
    m_cheatDot->setPosition(ccp(hudX + 5.f, hudY - 4.f));
    this->addChild(m_cheatDot, 90);

    m_fpsLabel = CCLabelBMFont::create("FPS: 60", "bigFont.fnt");
    m_fpsLabel->setAnchorPoint({ 0.f, 1.f });
    m_fpsLabel->setScale(0.30f);
    m_fpsLabel->setPosition(ccp(hudX + 16.f, hudY));
    this->addChild(m_fpsLabel, 90);

    m_cpsLabel = CCLabelBMFont::create("CPS: 0", "bigFont.fnt");
    m_cpsLabel->setAnchorPoint({ 0.f, 1.f });
    m_cpsLabel->setScale(0.30f);
    m_cpsLabel->setPosition(ccp(hudX, hudY - 13.f));
    this->addChild(m_cpsLabel, 90);

    m_accLabel = CCLabelBMFont::create("Noclip Acc: 100.00%", "bigFont.fnt");
    m_accLabel->setAnchorPoint({ 0.f, 1.f });
    m_accLabel->setScale(0.30f);
    m_accLabel->setPosition(ccp(hudX, hudY - 26.f));
    this->addChild(m_accLabel, 90);

    m_deathsLabel = CCLabelBMFont::create("Noclip Deaths: 0", "bigFont.fnt");
    m_deathsLabel->setAnchorPoint({ 0.f, 1.f });
    m_deathsLabel->setScale(0.30f);
    m_deathsLabel->setPosition(ccp(hudX, hudY - 39.f));
    this->addChild(m_deathsLabel, 90);

    // 3. Movable Mod Menu Panel with Clean Outline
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

    constexpr float PANEL_W = 382.f;
    constexpr float PANEL_H = 294.f;

    m_panel = CCLayerColor::create({ 14, 14, 24, 245 }, PANEL_W, PANEL_H);
    m_panel->ignoreAnchorPointForPosition(false);
    m_panel->setAnchorPoint({ 0.5f, 0.5f });
    m_panel->setPosition(state.windowPos);
    m_panel->setVisible(state.menuOpen);

    // Exact Outline around panel edges (inset by 1px so lines never clip)
    auto border = CCDrawNode::create();
    border->drawSegment(ccp(1.f, 1.f), ccp(PANEL_W - 1.f, 1.f), 1.5f, { 0.68f, 0.30f, 1.0f, 1.0f });
    border->drawSegment(ccp(PANEL_W - 1.f, 1.f), ccp(PANEL_W - 1.f, PANEL_H - 1.f), 1.5f, { 0.68f, 0.30f, 1.0f, 1.0f });
    border->drawSegment(ccp(PANEL_W - 1.f, PANEL_H - 1.f), ccp(1.f, PANEL_H - 1.f), 1.5f, { 0.68f, 0.30f, 1.0f, 1.0f });
    border->drawSegment(ccp(1.f, PANEL_H - 1.f), ccp(1.f, 1.f), 1.5f, { 0.68f, 0.30f, 1.0f, 1.0f });
    m_panel->addChild(border, 10);

    // Draggable Header Bar
    m_headerBar = CCNode::create();
    m_headerBar->setContentSize({ PANEL_W - 4.f, 26.f });
    m_headerBar->setPosition(ccp(2.f, PANEL_H - 28.f));

    auto headerBg = CCLayerColor::create({ 44, 20, 78, 255 }, PANEL_W - 4.f, 26.f);
    m_headerBar->addChild(headerBg);

    auto title = CCLabelBMFont::create("VantaMenu Kaiz x Faq v1 (Drag Both Ways)", "goldFont.fnt");
    title->setScale(0.39f);
    title->setPosition(ccp((PANEL_W - 4.f) * 0.5f, 13.f));
    m_headerBar->addChild(title);
    m_panel->addChild(m_headerBar, 2);

    auto menu = CCMenu::create();
    menu->setPosition(ccp(0.f, 0.f));
    m_panel->addChild(menu, 3);

    auto addToggle = [&](const char* name, bool* target, float x, float y) {
        auto offSpr = ButtonSprite::create("OFF", 30, true, "bigFont.fnt", "GJ_button_06.png", 17.f, 0.34f);
        auto onSpr = ButtonSprite::create("ON", 30, true, "bigFont.fnt", "GJ_button_01.png", 17.f, 0.34f);

        auto toggler = CCMenuItemExt::createToggler(onSpr, offSpr, [target](CCMenuItemToggler* sender) {
            *target = !sender->isToggled();
        });
        toggler->toggle(*target);
        toggler->setPosition(ccp(x, y));
        menu->addChild(toggler);

        auto lbl = CCLabelBMFont::create(name, "chatFont.fnt");
        lbl->setAnchorPoint({ 0.f, 0.5f });
        lbl->setScale(0.50f);
        lbl->setPosition(ccp(x + 20.f, y));
        m_panel->addChild(lbl);
    };

    // Left Column: Gameplay & Hitbox Toggles
    addToggle("Noclip", &state.noclip, 20.f, 248.f);
    addToggle("No Orb Death", &state.noOrbDeath, 20.f, 224.f);
    addToggle("Unlock Icons", &state.unlockIcons, 20.f, 200.f);
    addToggle("Hitbox Trail", &state.hitboxTrail, 20.f, 176.f);
    addToggle("Trail On Death", &state.trailOnDeath, 20.f, 152.f);

    // Right Column: Click Mods & Utility Toggles
    addToggle("Click Hold", &state.clickHold, 200.f, 248.f);
    addToggle("Hold Click", &state.holdClick, 200.f, 224.f);
    addToggle("Copy Level", &state.copyLevel, 200.f, 200.f);
    addToggle("Auto Song DL", &state.autoSongDownload, 200.f, 176.f);
    addToggle("Cheat Circle", &state.cheatIndicator, 200.f, 152.f);

    // HUD Label Toggles Row
    addToggle("FPS", &state.showFpsLabel, 20.f, 128.f);
    addToggle("CPS", &state.showCpsLabel, 110.f, 128.f);
    addToggle("Acc", &state.showNoclipAccLabel, 200.f, 128.f);
    addToggle("Deaths", &state.showNoclipDeathsLabel, 290.f, 128.f);

    auto addNumberInput = [&](int tag, const char* placeholder, float x, float y, float w, CCTextInputNode** outInput) {
        auto bg = CCLayerColor::create({ 28, 28, 44, 255 }, w, 18.f);
        bg->ignoreAnchorPointForPosition(false);
        bg->setAnchorPoint({ 0.5f, 0.5f });
        bg->setPosition(ccp(x, y));
        m_panel->addChild(bg, 4);

        auto input = CCTextInputNode::create(w - 4.f, 18.f, placeholder, "bigFont.fnt");
        input->setPosition(ccp(x, y));
        input->setScale(0.42f);
        input->setAllowedChars("0123456789");
        input->setMaxLabelLength(4);
        input->setDelegate(this);
        input->setTag(tag);
        m_panel->addChild(input, 6);
        *outInput = input;
    };

    // Custom Trail Max Frames (1..1000) + Number Input
    m_trailMaxLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_trailMaxLabel->setScale(0.45f);
    m_trailMaxLabel->setPosition(ccp(74.f, 104.f));
    m_panel->addChild(m_trailMaxLabel);

    addNumberInput(1, "1-1000", 158.f, 104.f, 52.f, &m_trailMaxInput);
    m_trailMaxInput->setString(fmt::format("{}", state.maxTrailFrames).c_str());

    // Custom Color Number Inputs (1..8 preset index)
    m_trailColLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_trailColLabel->setScale(0.44f);
    m_trailColLabel->setPosition(ccp(64.f, 80.f));
    m_panel->addChild(m_trailColLabel);
    addNumberInput(2, "1-8", 114.f, 80.f, 34.f, &m_trailColInput);
    m_trailColInput->setString(fmt::format("{}", state.trailColorIdx + 1).c_str());

    m_outColLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_outColLabel->setScale(0.44f);
    m_outColLabel->setPosition(ccp(176.f, 80.f));
    m_panel->addChild(m_outColLabel);
    addNumberInput(3, "1-8", 226.f, 80.f, 34.f, &m_outColInput);
    m_outColInput->setString(fmt::format("{}", state.outsideHitboxColorIdx + 1).c_str());

    m_inColLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_inColLabel->setScale(0.44f);
    m_inColLabel->setPosition(ccp(288.f, 80.f));
    m_panel->addChild(m_inColLabel);
    addNumberInput(4, "1-8", 338.f, 80.f, 34.f, &m_inColInput);
    m_inColInput->setString(fmt::format("{}", state.insideHitboxColorIdx + 1).c_str());

    auto addStepper = [&](float x, float y, CCLabelBMFont** outLbl, float widthStep, auto onMinus, auto onPlus) {
        auto minusSpr = ButtonSprite::create("-", 20, true, "bigFont.fnt", "GJ_button_06.png", 17.f, 0.40f);
        auto plusSpr = ButtonSprite::create("+", 20, true, "bigFont.fnt", "GJ_button_01.png", 17.f, 0.40f);

        auto minusBtn = CCMenuItemExt::createSpriteExtra(minusSpr, [this, onMinus](auto) {
            onMinus();
            refreshLabels();
        });
        minusBtn->setPosition(ccp(x, y));
        menu->addChild(minusBtn);

        *outLbl = CCLabelBMFont::create("", "chatFont.fnt");
        (*outLbl)->setScale(0.44f);
        (*outLbl)->setPosition(ccp(x + widthStep * 0.5f, y));
        m_panel->addChild(*outLbl);

        auto plusBtn = CCMenuItemExt::createSpriteExtra(plusSpr, [this, onPlus](auto) {
            onPlus();
            refreshLabels();
        });
        plusBtn->setPosition(ccp(x + widthStep, y));
        menu->addChild(plusBtn);
    };

    // Speed, FPS & Respawn Time Steppers
    addStepper(22.f, 52.f, &m_speedValLabel, 98.f,
        [&]() { state.speed = std::max(0.1f, std::round((state.speed - 0.1f) * 10.f) / 10.f); },
        [&]() { state.speed = std::min(5.0f, std::round((state.speed + 0.1f) * 10.f) / 10.f); }
    );
    addStepper(144.f, 52.f, &m_fpsValLabel, 104.f,
        [&]() {
            state.fpsBypassEnabled = true;
            state.targetFps = std::max(30, state.targetFps - 30);
            applyFpsSetting();
        },
        [&]() {
            state.fpsBypassEnabled = true;
            state.targetFps = std::min(360, state.targetFps + 30);
            applyFpsSetting();
        }
    );
    addStepper(272.f, 52.f, &m_respawnValLabel, 92.f,
        [&]() { state.respawnTime = std::max(0.0f, std::round((state.respawnTime - 0.1f) * 10.f) / 10.f); },
        [&]() { state.respawnTime = std::min(5.0f, std::round((state.respawnTime + 0.1f) * 10.f) / 10.f); }
    );

    // StartPos Switcher Controls
    auto prevSpSpr = ButtonSprite::create("< SP", 42, true, "bigFont.fnt", "GJ_button_04.png", 17.f, 0.34f);
    auto prevSpBtn = CCMenuItemExt::createSpriteExtra(prevSpSpr, [this](auto) {
        switchStartPos(-1);
        refreshLabels();
    });
    prevSpBtn->setPosition(ccp(42.f, 22.f));
    menu->addChild(prevSpBtn);

    m_spLabel = CCLabelBMFont::create("SP: Default", "chatFont.fnt");
    m_spLabel->setScale(0.45f);
    m_spLabel->setPosition(ccp(108.f, 22.f));
    m_panel->addChild(m_spLabel);

    auto nextSpSpr = ButtonSprite::create("SP >", 42, true, "bigFont.fnt", "GJ_button_04.png", 17.f, 0.34f);
    auto nextSpBtn = CCMenuItemExt::createSpriteExtra(nextSpSpr, [this](auto) {
        switchStartPos(1);
        refreshLabels();
    });
    nextSpBtn->setPosition(ccp(174.f, 22.f));
    menu->addChild(nextSpBtn);

    // Background Theme Switcher & Custom Image Button
    auto themeSpr = ButtonSprite::create("BG Theme", 62, true, "bigFont.fnt", "GJ_button_05.png", 17.f, 0.34f);
    auto themeBtn = CCMenuItemExt::createSpriteExtra(themeSpr, [this](auto) {
        cycleTheme();
        refreshLabels();
    });
    themeBtn->setPosition(ccp(242.f, 22.f));
    menu->addChild(themeBtn);

    auto imgSpr = ButtonSprite::create("Custom BG", 64, true, "bigFont.fnt", "GJ_button_02.png", 17.f, 0.34f);
    auto imgBtn = CCMenuItemExt::createSpriteExtra(imgSpr, [this](auto) {
        openCustomImagePicker();
    });
    imgBtn->setPosition(ccp(324.f, 22.f));
    menu->addChild(imgBtn);

    m_themeValLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_themeValLabel->setScale(0.42f);
    m_themeValLabel->setPosition(ccp(282.f, 36.f));
    m_panel->addChild(m_themeValLabel);

    refreshLabels();
    this->addChild(m_panel, 101);
}

void MenuOverlay::textChanged(CCTextInputNode* input) {
    if (!input) return;
    auto& state = ModState::get();
    std::string txt = input->getString();
    if (txt.empty()) return;

    int val = std::atoi(txt.c_str());
    int tag = input->getTag();

    if (tag == 1) {
        state.maxTrailFrames = std::clamp(val, 1, 1000);
    } else if (tag == 2) {
        state.trailColorIdx = std::clamp(val - 1, 0, 7);
    } else if (tag == 3) {
        state.outsideHitboxColorIdx = std::clamp(val - 1, 0, 7);
    } else if (tag == 4) {
        state.insideHitboxColorIdx = std::clamp(val - 1, 0, 7);
    }
    refreshLabels();
}

void MenuOverlay::refreshLabels() {
    auto& state = ModState::get();
    const auto& presets = ModState::getColorPresets();

    if (m_speedValLabel) m_speedValLabel->setString(fmt::format("Spd:{:.1f}x", state.speed).c_str());
    if (m_fpsValLabel) m_fpsValLabel->setString(fmt::format("FPS:{}", state.targetFps).c_str());
    if (m_respawnValLabel) m_respawnValLabel->setString(fmt::format("Resp:{:.1f}s", state.respawnTime).c_str());
    if (m_trailMaxLabel) m_trailMaxLabel->setString(fmt::format("Trail Max: {}/1000", state.maxTrailFrames).c_str());

    if (m_trailColLabel) {
        m_trailColLabel->setString(fmt::format("Trl:{}", presets[state.trailColorIdx].name).c_str());
    }
    if (m_outColLabel) {
        m_outColLabel->setString(fmt::format("Out:{}", presets[state.outsideHitboxColorIdx].name).c_str());
    }
    if (m_inColLabel) {
        m_inColLabel->setString(fmt::format("In:{}", presets[state.insideHitboxColorIdx].name).c_str());
    }
    if (m_spLabel) {
        if (state.activeStartPosIndex < 0) {
            m_spLabel->setString("SP: Default");
        } else {
            m_spLabel->setString(fmt::format("SP: #{}", state.activeStartPosIndex + 1).c_str());
        }
    }
    if (m_themeValLabel) {
        auto theme = Mod::get()->getSettingValue<std::string>("bg-theme");
        m_themeValLabel->setString(fmt::format("BG: {}", theme).c_str());
    }
}

void MenuOverlay::switchStartPos(int delta) {
    auto playLayer = PlayLayer::get();
    if (!playLayer || !playLayer->m_objects) return;

    std::vector<StartPosObject*> startPositions;
    for (auto* sp : CCArrayExt<StartPosObject*>(playLayer->m_objects)) {
        if (sp) {
            startPositions.push_back(sp);
        }
    }

    if (startPositions.empty()) return;

    auto& state = ModState::get();
    int count = static_cast<int>(startPositions.size());
    if (state.activeStartPosIndex < 0) {
        state.activeStartPosIndex = (delta > 0) ? 0 : (count - 1);
    } else {
        state.activeStartPosIndex = (state.activeStartPosIndex + delta + count) % count;
    }

    auto targetSp = startPositions[state.activeStartPosIndex];
    auto spPos = targetSp->getPosition();
    if (playLayer->m_player1) {
        playLayer->m_player1->setPosition(spPos);
        playLayer->m_player1->m_position = spPos;
    }
    playLayer->resetLevel();
}

void MenuOverlay::clampPositionsToScreen() {
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    auto& state = ModState::get();

    state.buttonPos.x = std::clamp(state.buttonPos.x, 24.f, winSize.width - 24.f);
    state.buttonPos.y = std::clamp(state.buttonPos.y, 24.f, winSize.height - 24.f);

    state.windowPos.x = std::clamp(state.windowPos.x, 191.f, std::max(191.f, winSize.width - 191.f));
    state.windowPos.y = std::clamp(state.windowPos.y, 147.f, std::max(147.f, winSize.height - 147.f));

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
    Mod::get()->setSettingValue<std::string>("bg-theme", std::string("Custom Image"));
    refreshLabels();
    auto curPath = Mod::get()->getSettingValue<std::string>("custom-bg-image");
    FLAlertLayer::create(
        "Custom Background",
        fmt::format("Theme set to <cy>Custom Image</c>.\nSet image path in Geode Mod Settings (<cg>Custom Background Image Path</c>).\nCurrent: <cy>{}</c>", curPath.empty() ? "(none)" : curPath),
        "OK"
    )->show();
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

    bool hideBothWays = Mod::get()->getSettingValue<bool>("hide-menu-both-ways");
    if (hideBothWays) {
        if (m_toggleBtn) m_toggleBtn->setVisible(false);
        if (m_panel) m_panel->setVisible(false);
    } else {
        if (m_toggleBtn) m_toggleBtn->setVisible(true);
        if (m_panel) m_panel->setVisible(state.menuOpen);
    }

    if (dt > 0.0001f) {
        float instantFps = 1.0f / dt;
        state.currentFps = state.currentFps * 0.9f + instantFps * 0.1f;
    }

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
            m_cheatDot->drawDot(ccp(0.f, 0.f), 5.5f, dotColor);
            m_cheatDot->drawCircle(ccp(0.f, 0.f), 5.5f, { 1.f, 1.f, 1.f, 
