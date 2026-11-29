#include "MenuOverlay.hpp"
#include "HudOverlay.hpp"
#include "ModState.hpp"
#include <algorithm>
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
        state.buttonPos = ccp(46.f, winSize.height * 0.56f);
    }

    state.windowPos = ccp(winSize.width * 0.5f, winSize.height * 0.5f);

    // 1. Clean Floating VM Toggle Button
    m_toggleBtn = CCNode::create();
    m_toggleBtn->setContentSize({ 42.f, 42.f });
    m_toggleBtn->setAnchorPoint({ 0.5f, 0.5f });
    m_toggleBtn->setPosition(state.buttonPos);

    auto btnBg = CCDrawNode::create();
    btnBg->drawDot(ccp(21.f, 21.f), 20.5f, { 0.72f, 0.35f, 1.0f, 1.0f });
    btnBg->drawDot(ccp(21.f, 21.f), 18.2f, { 0.12f, 0.09f, 0.22f, 0.96f });
    m_toggleBtn->addChild(btnBg, 1);

    auto btnText = CCLabelBMFont::create("VM", "goldFont.fnt");
    btnText->setScale(0.50f);
    btnText->setPosition(ccp(21.f, 21.5f));
    m_toggleBtn->addChild(btnText, 2);
    this->addChild(m_toggleBtn, 100);

    // 2. Top-Left Live HUD Overlay
    this->addChild(HudOverlay::create(), 90);

    // 3. Fixed Mod Menu Panel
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

    constexpr float PANEL_W = 436.f;
    constexpr float PANEL_H = 324.f;

    m_panel = CCLayerColor::create({ 16, 16, 28, 250 }, PANEL_W, PANEL_H);
    m_panel->ignoreAnchorPointForPosition(false);
    m_panel->setAnchorPoint({ 0.5f, 0.5f });
    m_panel->setPosition(state.windowPos);
    m_panel->setVisible(state.menuOpen);

    // Crisp Inner Border
    auto border = CCDrawNode::create();
    ccColor4F borderCol = { 0.72f, 0.35f, 1.0f, 1.0f };
    border->drawSegment(ccp(2.f, 2.f), ccp(PANEL_W - 2.f, 2.f), 1.5f, borderCol);
    border->drawSegment(ccp(PANEL_W - 2.f, 2.f), ccp(PANEL_W - 2.f, PANEL_H - 2.f), 1.5f, borderCol);
    border->drawSegment(ccp(PANEL_W - 2.f, PANEL_H - 2.f), ccp(2.f, PANEL_H - 2.f), 1.5f, borderCol);
    border->drawSegment(ccp(2.f, PANEL_H - 2.f), ccp(2.f, 2.f), 1.5f, borderCol);
    m_panel->addChild(border, 10);

    // Fixed Header Bar
    m_headerBar = CCNode::create();
    m_headerBar->setContentSize({ PANEL_W - 8.f, 24.f });
    m_headerBar->setPosition(ccp(4.f, PANEL_H - 28.f));

    auto headerBg = CCLayerColor::create({ 46, 22, 82, 255 }, PANEL_W - 8.f, 24.f);
    m_headerBar->addChild(headerBg);

    auto title = CCLabelBMFont::create("VantaMenu Kaiz x Faq v1", "goldFont.fnt");
    title->setScale(0.38f);
    title->setPosition(ccp((PANEL_W - 8.f) * 0.5f, 12.f));
    m_headerBar->addChild(title);
    m_panel->addChild(m_headerBar, 2);

    auto menu = CCMenu::create();
    menu->setPosition(ccp(0.f, 0.f));
    m_panel->addChild(menu, 5);

    auto addToggle = [&](const char* name, bool* target, float x, float y, float labelGap, float textScale) {
        auto offSpr = ButtonSprite::create("OFF", 22, true, "bigFont.fnt", "GJ_button_06.png", 14.f, 0.24f);
        auto onSpr = ButtonSprite::create("ON", 22, true, "bigFont.fnt", "GJ_button_01.png", 14.f, 0.24f);

        auto toggler = CCMenuItemExt::createToggler(onSpr, offSpr, [target](CCMenuItemToggler* sender) {
            *target = !sender->isToggled();
        });
        toggler->toggle(*target);
        toggler->setPosition(ccp(x, y));
        menu->addChild(toggler);

        auto lbl = CCLabelBMFont::create(name, "chatFont.fnt");
        lbl->setAnchorPoint({ 0.f, 0.5f });
        lbl->setScale(textScale);
        lbl->setPosition(ccp(x + labelGap, y));
        m_panel->addChild(lbl, 4);
    };

    // Left Column: Gameplay & Utility Toggles
    addToggle("Noclip", &state.noclip, 30.f, 274.f, 22.f, 0.42f);
    addToggle("No Orb Death", &state.noOrbDeath, 30.f, 250.f, 22.f, 0.42f);
    addToggle("Unlock Icons", &state.unlockIcons, 30.f, 226.f, 22.f, 0.42f);
    addToggle("Copy Level", &state.copyLevel, 30.f, 202.f, 22.f, 0.42f);
    addToggle("Auto Song DL", &state.autoSongDownload, 30.f, 178.f, 22.f, 0.42f);
    addToggle("Cheat Circle", &state.cheatIndicator, 30.f, 154.f, 22.f, 0.42f);

    // Right Column: [ HITBOX ] Section (Hitbox Trail, Trail On Death, Click Hold, Hold Click)
    auto hbHeader = CCLabelBMFont::create("[ HITBOX ]", "goldFont.fnt");
    hbHeader->setAnchorPoint({ 0.f, 0.5f });
    hbHeader->setScale(0.32f);
    hbHeader->setPosition(ccp(212.f, 274.f));
    m_panel->addChild(hbHeader, 4);

    addToggle("Hitbox Trail", &state.hitboxTrail, 226.f, 250.f, 22.f, 0.42f);
    addToggle("Trail On Death", &state.trailOnDeath, 226.f, 226.f, 22.f, 0.42f);
    addToggle("Click Hold", &state.clickHold, 226.f, 202.f, 22.f, 0.42f);
    addToggle("Hold Click", &state.holdClick, 226.f, 178.f, 22.f, 0.42f);

    // Graphics Settings Row
    auto gfxHeader = CCLabelBMFont::create("GFX:", "goldFont.fnt");
    gfxHeader->setAnchorPoint({ 0.f, 0.5f });
    gfxHeader->setScale(0.30f);
    gfxHeader->setPosition(ccp(14.f, 128.f));
    m_panel->addChild(gfxHeader, 4);

    addToggle("FPS", &state.showFpsLabel, 64.f, 128.f, 18.f, 0.38f);
    addToggle("CPS", &state.showCpsLabel, 148.f, 128.f, 18.f, 0.38f);
    addToggle("Acc", &state.showNoclipAccLabel, 232.f, 128.f, 18.f, 0.38f);
    addToggle("Deaths", &state.showNoclipDeathsLabel, 316.f, 128.f, 18.f, 0.38f);

    auto addNumberInput = [&](int tag, const char* placeholder, float x, float y, float w, CCTextInputNode** outInput) {
        auto frame = CCDrawNode::create();
        ccColor4F edge = { 0.55f, 0.28f, 0.85f, 0.85f };
        float hw = w * 0.5f;
        float hh = 8.5f;
        frame->drawSegment(ccp(x - hw, y - hh), ccp(x + hw, y - hh), 1.f, edge);
        frame->drawSegment(ccp(x + hw, y - hh), ccp(x + hw, y + hh), 1.f, edge);
        frame->drawSegment(ccp(x + hw, y + hh), ccp(x - hw, y + hh), 1.f, edge);
        frame->drawSegment(ccp(x - hw, y + hh), ccp(x - hw, y - hh), 1.f, edge);
        m_panel->addChild(frame, 4);

        auto input = CCTextInputNode::create(w - 4.f, 16.f, placeholder, "bigFont.fnt");
        input->setPosition(ccp(x, y));
        input->setScale(0.36f);
        input->setAllowedChars("0123456789");
        input->setMaxLabelLength(4);
        input->setDelegate(this);
        input->setTag(tag);
        m_panel->addChild(input, 6);
        *outInput = input;
    };

    // Custom Trail Max Frames (1..1000)
    m_trailMaxLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_trailMaxLabel->setAnchorPoint({ 0.f, 0.5f });
    m_trailMaxLabel->setScale(0.40f);
    m_trailMaxLabel->setPosition(ccp(16.f, 104.f));
    m_panel->addChild(m_trailMaxLabel, 4);

    addNumberInput(1, "1-1000", 174.f, 104.f, 54.f, &m_trailMaxInput);
    m_trailMaxInput->setString(fmt::format("{}", state.maxTrailFrames).c_str());

    // Custom Color Number Inputs (1..8): Hitbox, Hold Hitbox & Trail
    m_outColLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_outColLabel->setAnchorPoint({ 0.f, 0.5f });
    m_outColLabel->setScale(0.37f);
    m_outColLabel->setPosition(ccp(16.f, 82.f));
    m_panel->addChild(m_outColLabel, 4);
    addNumberInput(3, "1-8", 122.f, 82.f, 28.f, &m_outColInput);
    m_outColInput->setString(fmt::format("{}", state.hitboxColorIdx + 1).c_str());

    m_inColLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_inColLabel->setAnchorPoint({ 0.f, 0.5f });
    m_inColLabel->setScale(0.37f);
    m_inColLabel->setPosition(ccp(156.f, 82.f));
    m_panel->addChild(m_inColLabel, 4);
    addNumberInput(4, "1-8", 268.f, 82.f, 28.f, &m_inColInput);
    m_inColInput->setString(fmt::format("{}", state.holdHitboxColorIdx + 1).c_str());

    m_trailColLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_trailColLabel->setAnchorPoint({ 0.f, 0.5f });
    m_trailColLabel->setScale(0.37f);
    m_trailColLabel->setPosition(ccp(302.f, 82.f));
    m_panel->addChild(m_trailColLabel, 4);
    addNumberInput(2, "1-8", 406.f, 82.f, 28.f, &m_trailColInput);
    m_trailColInput->setString(fmt::format("{}", state.trailColorIdx + 1).c_str());

    auto addStepper = [&](float minusX, float plusX, float y, CCLabelBMFont** outLbl, auto onMinus, auto onPlus) {
        auto minusSpr = ButtonSprite::create("-", 16, true, "bigFont.fnt", "GJ_button_06.png", 14.f, 0.28f);
        auto plusSpr = ButtonSprite::create("+", 16, true, "bigFont.fnt", "GJ_button_01.png", 14.f, 0.28f);

        auto minusBtn = CCMenuItemExt::createSpriteExtra(minusSpr, [this, onMinus](auto) {
            onMinus();
            refreshLabels();
        });
        minusBtn->setPosition(ccp(minusX, y));
        menu->addChild(minusBtn);

        *outLbl = CCLabelBMFont::create("", "chatFont.fnt");
        (*outLbl)->setScale(0.38f);
        (*outLbl)->setPosition(ccp((minusX + plusX) * 0.5f, y));
        m_panel->addChild(*outLbl, 4);

        auto plusBtn = CCMenuItemExt::createSpriteExtra(plusSpr, [this, onPlus](auto) {
            onPlus();
            refreshLabels();
        });
        plusBtn->setPosition(ccp(plusX, y));
        menu->addChild(plusBtn);
    };

    // Speed, FPS & Respawn Time Steppers
    addStepper(30.f, 128.f, 58.f, &m_speedValLabel,
        [&]() { state.speed = std::max(0.1f, std::round((state.speed - 0.1f) * 10.f) / 10.f); },
        [&]() { state.speed = std::min(5.0f, std::round((state.speed + 0.1f) * 10.f) / 10.f); }
    );
    addStepper(168.f, 268.f, 58.f, &m_fpsValLabel,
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
    addStepper(306.f, 404.f, 58.f, &m_respawnValLabel,
        [&]() { state.respawnTime = std::max(0.0f, std::round((state.respawnTime - 0.1f) * 10.f) / 10.f); },
        [&]() { state.respawnTime = std::min(5.0f, std::round((state.respawnTime + 0.1f) * 10.f) / 10.f); }
    );

    // Bottom Row: StartPos Switcher & BG Controls
    auto prevSpSpr = ButtonSprite::create("< SP", 34, true, "bigFont.fnt", "GJ_button_04.png", 14.f, 0.25f);
    auto prevSpBtn = CCMenuItemExt::createSpriteExtra(prevSpSpr, [this](auto) {
        switchStartPos(-1);
        refreshLabels();
    });
    prevSpBtn->setPosition(ccp(34.f, 20.f));
    menu->addChild(prevSpBtn);

    m_spLabel = CCLabelBMFont::create("SP: Default", "chatFont.fnt");
    m_spLabel->setScale(0.38f);
    m_spLabel->setPosition(ccp(92.f, 20.f));
    m_panel->addChild(m_spLabel, 4);

    auto nextSpSpr = ButtonSprite::create("SP >", 34, true, "bigFont.fnt", "GJ_button_04.png", 14.f, 0.25f);
    auto nextSpBtn = CCMenuItemExt::createSpriteExtra(nextSpSpr, [this](auto) {
        switchStartPos(1);
        refreshLabels();
    });
    nextSpBtn->setPosition(ccp(150.f, 20.f));
    menu->addChild(nextSpBtn);

    m_themeValLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_themeValLabel->setScale(0.35f);
    m_themeValLabel->setPosition(ccp(308.f, 38.f));
    m_panel->addChild(m_themeValLabel, 4);

    auto themeSpr = ButtonSprite::create("Theme", 52, true, "bigFont.fnt", "GJ_button_05.png", 14.f, 0.25f);
    auto themeBtn = CCMenuItemExt::createSpriteExtra(themeSpr, [this](auto) {
        cycleTheme();
        refreshLabels();
    });
    themeBtn->setPosition(ccp(254.f, 19.f));
    menu->addChild(themeBtn);

    auto imgSpr = ButtonSprite::create("Custom BG", 60, true, "bigFont.fnt", "GJ_button_02.png", 14.f, 0.25f);
    auto imgBtn = CCMenuItemExt::createSpriteExtra(imgSpr, [this](auto) {
        openCustomImagePicker();
    });
    imgBtn->setPosition(ccp(356.f, 19.f));
    menu->addChild(imgBtn);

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
        state.hitboxColorIdx = std::clamp(val - 1, 0, 7);
    } else if (tag == 4) {
        state.holdHitboxColorIdx = std::clamp(val - 1, 0, 7);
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

    if (m_outColLabel) {
        m_outColLabel->setString(fmt::format("Box:{}", presets[state.hitboxColorIdx].name).c_str());
    }
    if (m_inColLabel) {
        m_inColLabel->setString(fmt::format("Hold:{}", presets[state.holdHitboxColorIdx].name).c_str());
    }
    if (m_trailColLabel) {
        m_trailColLabel->setString(fmt::format("Trl:{}", presets[state.trailColorIdx].name).c_str());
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
    state.windowPos = ccp(winSize.width * 0.5f, winSize.height * 0.5f);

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
        "None", "Cherry Blossom", "Summer", "Winter", "Spring", "Fire", "Galaxy", "Custom Image"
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
        m_panel->setPosition(ccp(CCDirector::sharedDirector()->getWinSize().width * 0.5f, CCDirector::sharedDirector()->getWinSize().height * 0.5f));
        m_panel->setVisible(state.menuOpen);
    }
}

void MenuOverlay::update(float dt) {
    auto& state = ModState::get();
    clampPositionsToScreen();

    bool hideBothWays = Mod::get()->getSettingValue<bool>("hide-menu-both-ways");
    if (hideBothWays) {
        if (m_toggleBtn) m_toggleBtn->setVisible(false);
        if (m_panel) m_panel->setVisible(false);
    } else {
        if (m_toggleBtn) m_toggleBtn->setVisible(true);
        if (m_panel) m_panel->setVisible(state.menuOpen);
    }
}

bool MenuOverlay::ccTouchBegan(CCTouch* touch, CCEvent* event) {
    if (Mod::get()->getSettingValue<bool>("hide-menu-both-ways")) return false;

    auto loc = this->convertTouchToNodeSpace(touch);
    m_touchStartPos = loc;
    m_hasMoved = false;
    m_dragTarget = DragTarget::None;

    if (m_toggleBtn && m_toggleBtn->isVisible()) {
        if (m_toggleBtn->boundingBox().containsPoint(loc)) {
            m_dragTarget = DragTarget::Button;
            m_nodeStartPos = m_toggleBtn->getPosition();
            return true;
        }
    }

    return false;
}

void MenuOverlay::ccTouchMoved(CCTouch* touch, CCEvent* event) {
    if (m_dragTarget != DragTarget::Button) return;

    auto loc = this->convertTouchToNodeSpace(touch);
    auto delta = loc - m_touchStartPos;
    if (delta.getLength() > 6.0f) {
        m_hasMoved = true;
    }

    auto& state = ModState::get();
    state.buttonPos = m_nodeStartPos + delta;
    clampPositionsToScreen();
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
