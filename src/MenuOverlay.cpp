#include "MenuOverlay.hpp"
#include "HudOverlay.hpp"
#include "ModState.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

using namespace geode::prelude;

namespace {
    enum class ActiveDrag {
        None,
        Button,
        Panel
    };

    ActiveDrag s_activeDrag = ActiveDrag::None;
}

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
        state.buttonPos = ccp(52.f, winSize.height * 0.56f);
    }

    if (state.windowPos.x <= 0.f || state.windowPos.y <= 0.f) {
        state.windowPos = ccp(winSize.width * 0.5f, winSize.height * 0.5f);
    }

    // 1. Stylish Floating VM Toggle Button
    m_toggleBtn = CCNode::create();
    m_toggleBtn->setContentSize({ 48.f, 48.f });
    m_toggleBtn->setAnchorPoint({ 0.5f, 0.5f });
    m_toggleBtn->setPosition(state.buttonPos);

    auto btnBg = CCDrawNode::create();
    btnBg->drawDot(ccp(24.f, 24.f), 23.5f, { 0.78f, 0.36f, 1.00f, 0.95f });
    btnBg->drawDot(ccp(24.f, 24.f), 20.8f, { 0.13f, 0.09f, 0.24f, 0.96f });
    m_toggleBtn->addChild(btnBg, 1);

    auto btnText = CCLabelBMFont::create("VM", "goldFont.fnt");
    btnText->setScale(0.58f);
    btnText->setPosition(ccp(24.f, 24.5f));
    m_toggleBtn->addChild(btnText, 2);
    this->addChild(m_toggleBtn, 100);

    // 2. Top-Left Live HUD Overlay
    this->addChild(HudOverlay::create(), 90);

    // 3. Movable Stylish Mod Menu Panel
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

    constexpr float PANEL_W = 468.f;
    constexpr float PANEL_H = 342.f;

    m_panel = CCLayerColor::create({ 15, 14, 28, 252 }, PANEL_W, PANEL_H);
    m_panel->ignoreAnchorPointForPosition(false);
    m_panel->setAnchorPoint({ 0.5f, 0.5f });
    m_panel->setPosition(state.windowPos);
    m_panel->setVisible(state.menuOpen);

    auto border = CCDrawNode::create();
    ccColor4F outerCol = { 0.78f, 0.36f, 1.00f, 1.00f };
    ccColor4F innerCol = { 0.36f, 0.78f, 1.00f, 0.45f };
    border->drawSegment(ccp(2.f, 2.f), ccp(PANEL_W - 2.f, 2.f), 1.8f, outerCol);
    border->drawSegment(ccp(PANEL_W - 2.f, 2.f), ccp(PANEL_W - 2.f, PANEL_H - 2.f), 1.8f, outerCol);
    border->drawSegment(ccp(PANEL_W - 2.f, PANEL_H - 2.f), ccp(2.f, PANEL_H - 2.f), 1.8f, outerCol);
    border->drawSegment(ccp(2.f, PANEL_H - 2.f), ccp(2.f, 2.f), 1.8f, outerCol);

    border->drawSegment(ccp(6.f, 6.f), ccp(PANEL_W - 6.f, 6.f), 0.9f, innerCol);
    border->drawSegment(ccp(PANEL_W - 6.f, 6.f), ccp(PANEL_W - 6.f, PANEL_H - 34.f), 0.9f, innerCol);
    border->drawSegment(ccp(PANEL_W - 6.f, PANEL_H - 34.f), ccp(6.f, PANEL_H - 34.f), 0.9f, innerCol);
    border->drawSegment(ccp(6.f, PANEL_H - 34.f), ccp(6.f, 6.f), 0.9f, innerCol);
    m_panel->addChild(border, 10);

    m_headerBar = CCNode::create();
    m_headerBar->setContentSize({ PANEL_W - 8.f, 26.f });
    m_headerBar->setPosition(ccp(4.f, PANEL_H - 30.f));

    auto headerBg = CCLayerColor::create({ 56, 22, 98, 255 }, PANEL_W - 8.f, 26.f);
    m_headerBar->addChild(headerBg);

    auto title = CCLabelBMFont::create("VANTAMENU  KAIZ x FAQ v1", "goldFont.fnt");
    title->setScale(0.44f);
    title->setPosition(ccp((PANEL_W - 8.f) * 0.5f, 13.f));
    m_headerBar->addChild(title);
    m_panel->addChild(m_headerBar, 2);

    auto menu = CCMenu::create();
    menu->setPosition(ccp(0.f, 0.f));
    m_panel->addChild(menu, 5);

    auto addToggle = [&](const char* name, bool* target, float x, float y, float labelGap, float textScale, float btnScale = 0.28f) {
        auto offSpr = ButtonSprite::create("OFF", 26, true, "bigFont.fnt", "GJ_button_06.png", 16.f, btnScale);
        auto onSpr = ButtonSprite::create("ON", 26, true, "bigFont.fnt", "GJ_button_01.png", 16.f, btnScale);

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

    addToggle("Noclip", &state.noclip, 34.f, 290.f, 24.f, 0.48f);
    addToggle("No Orb Death", &state.noOrbDeath, 34.f, 264.f, 24.f, 0.48f);
    addToggle("Unlock Icons", &state.unlockIcons, 34.f, 238.f, 24.f, 0.48f);
    addToggle("Copy Level", &state.copyLevel, 34.f, 212.f, 24.f, 0.48f);
    addToggle("Auto Song DL", &state.autoSongDownload, 34.f, 186.f, 24.f, 0.48f);
    addToggle("Cheat Circle", &state.cheatIndicator, 34.f, 160.f, 24.f, 0.48f);

    auto hbHeader = CCLabelBMFont::create("[ HITBOX & CLICKS ]", "goldFont.fnt");
    hbHeader->setAnchorPoint({ 0.f, 0.5f });
    hbHeader->setScale(0.36f);
    hbHeader->setPosition(ccp(224.f, 290.f));
    m_panel->addChild(hbHeader, 4);

    addToggle("Hitbox Trail", &state.hitboxTrail, 238.f, 264.f, 24.f, 0.48f);
    addToggle("Trail On Death", &state.trailOnDeath, 238.f, 238.f, 24.f, 0.48f);
    addToggle("Click Hold", &state.clickHold, 238.f, 212.f, 24.f, 0.48f);
    addToggle("Hold Click", &state.holdClick, 238.f, 186.f, 24.f, 0.48f);

    auto gfxHeader = CCLabelBMFont::create("HUD:", "goldFont.fnt");
    gfxHeader->setAnchorPoint({ 0.f, 0.5f });
    gfxHeader->setScale(0.34f);
    gfxHeader->setPosition(ccp(16.f, 132.f));
    m_panel->addChild(gfxHeader, 4);

    addToggle("FPS", &state.showFpsLabel, 68.f, 132.f, 20.f, 0.44f, 0.26f);
    addToggle("CPS", &state.showCpsLabel, 158.f, 132.f, 20.f, 0.44f, 0.26f);
    addToggle("Acc", &state.showNoclipAccLabel, 248.f, 132.f, 20.f, 0.44f, 0.26f);
    addToggle("Deaths", &state.showNoclipDeathsLabel, 338.f, 132.f, 20.f, 0.44f, 0.26f);

    auto addNumberInput = [&](int tag, const char* placeholder, float x, float y, float w, CCTextInputNode** outInput) {
        auto frame = CCDrawNode::create();
        ccColor4F edge = { 0.68f, 0.34f, 0.96f, 0.90f };
        float hw = w * 0.5f;
        float hh = 9.5f;
        frame->drawSegment(ccp(x - hw, y - hh), ccp(x + hw, y - hh), 1.1f, edge);
        frame->drawSegment(ccp(x + hw, y - hh), ccp(x + hw, y + hh), 1.1f, edge);
        frame->drawSegment(ccp(x + hw, y + hh), ccp(x - hw, y + hh), 1.1f, edge);
        frame->drawSegment(ccp(x - hw, y + hh), ccp(x - hw, y - hh), 1.1f, edge);
        m_panel->addChild(frame, 4);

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

    m_trailMaxLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_trailMaxLabel->setAnchorPoint({ 0.f, 0.5f });
    m_trailMaxLabel->setScale(0.45f);
    m_trailMaxLabel->setPosition(ccp(18.f, 106.f));
    m_panel->addChild(m_trailMaxLabel, 4);

    addNumberInput(1, "1-1000", 192.f, 106.f, 60.f, &m_trailMaxInput);
    m_trailMaxInput->setString(fmt::format("{}", state.maxTrailFrames).c_str());

    m_outColLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_outColLabel->setAnchorPoint({ 0.f, 0.5f });
    m_outColLabel->setScale(0.42f);
    m_outColLabel->setPosition(ccp(18.f, 82.f));
    m_panel->addChild(m_outColLabel, 4);
    addNumberInput(3, "1-8", 132.f, 82.f, 30.f, &m_outColInput);
    m_outColInput->setString(fmt::format("{}", state.hitboxColorIdx + 1).c_str());

    m_inColLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_inColLabel->setAnchorPoint({ 0.f, 0.5f });
    m_inColLabel->setScale(0.42f);
    m_inColLabel->setPosition(ccp(168.f, 82.f));
    m_panel->addChild(m_inColLabel, 4);
    addNumberInput(4, "1-8", 286.f, 82.f, 30.f, &m_inColInput);
    m_inColInput->setString(fmt::format("{}", state.holdHitboxColorIdx + 1).c_str());

    m_trailColLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_trailColLabel->setAnchorPoint({ 0.f, 0.5f });
    m_trailColLabel->setScale(0.42f);
    m_trailColLabel->setPosition(ccp(322.f, 82.f));
    m_panel->addChild(m_trailColLabel, 4);
    addNumberInput(2, "1-8", 434.f, 82.f, 30.f, &m_trailColInput);
    m_trailColInput->setString(fmt::format("{}", state.trailColorIdx + 1).c_str());

    auto addStepper = [&](float minusX, float plusX, float y, CCLabelBMFont** outLbl, auto onMinus, auto onPlus) {
        auto minusSpr = ButtonSprite::create("-", 18, true, "bigFont.fnt", "GJ_button_06.png", 16.f, 0.32f);
        auto plusSpr = ButtonSprite::create("+", 18, true, "bigFont.fnt", "GJ_button_01.png", 16.f, 0.32f);

        auto minusBtn = CCMenuItemExt::createSpriteExtra(minusSpr, [this, onMinus](auto) {
            onMinus();
            refreshLabels();
        });
        minusBtn->setPosition(ccp(minusX, y));
        menu->addChild(minusBtn);

        *outLbl = CCLabelBMFont::create("", "chatFont.fnt");
        (*outLbl)->setScale(0.43f);
        (*outLbl)->setPosition(ccp((minusX + plusX) * 0.5f, y));
        m_panel->addChild(*outLbl, 4);

        auto plusBtn = CCMenuItemExt::createSpriteExtra(plusSpr, [this, onPlus](auto) {
            onPlus();
            refreshLabels();
        });
        plusBtn->setPosition(ccp(plusX, y));
        menu->addChild(plusBtn);
    };

    addStepper(34.f, 138.f, 56.f, &m_speedValLabel,
        [&]() { state.speed = std::max(0.1f, std::round((state.speed - 0.1f) * 10.f) / 10.f); },
        [&]() { state.speed = std::min(5.0f, std::round((state.speed + 0.1f) * 10.f) / 10.f); }
    );
    addStepper(180.f, 286.f, 56.f, &m_fpsValLabel,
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
    addStepper(326.f, 434.f, 56.f, &m_respawnValLabel,
        [&]() { state.respawnTime = std::max(0.0f, std::round((state.respawnTime - 0.1f) * 10.f) / 10.f); },
        [&]() { state.respawnTime = std::min(5.0f, std::round((state.respawnTime + 0.1f) * 10.f) / 10.f); }
    );

    auto prevSpSpr = ButtonSprite::create("< SP", 38, true, "bigFont.fnt", "GJ_button_04.png", 16.f, 0.28f);
    auto prevSpBtn = CCMenuItemExt::createSpriteExtra(prevSpSpr, [this](auto) {
        switchStartPos(-1);
        refreshLabels();
    });
    prevSpBtn->setPosition(ccp(38.f, 22.f));
    menu->addChild(prevSpBtn);

    m_spLabel = CCLabelBMFont::create("SP: Default", "chatFont.fnt");
    m_spLabel->setScale(0.42f);
    m_spLabel->setPosition(ccp(102.f, 22.f));
    m_panel->addChild(m_spLabel, 4);

    auto nextSpSpr = ButtonSprite::create("SP >", 38, true, "bigFont.fnt", "GJ_button_04.png", 16.f, 0.28f);
    auto nextSpBtn = CCMenuItemExt::createSpriteExtra(nextSpSpr, [this](auto) {
        switchStartPos(1);
        refreshLabels();
    });
    nextSpBtn->setPosition(ccp(166.f, 22.f));
    menu->addChild(nextSpBtn);

    m_themeValLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_themeValLabel->setScale(0.40f);
    m_themeValLabel->setPosition(ccp(332.f, 38.f));
    m_panel->addChild(m_themeValLabel, 4);

    auto themeSpr = ButtonSprite::create("Theme", 58, true, "bigFont.fnt", "GJ_button_05.png", 16.f, 0.28f);
    auto themeBtn = CCMenuItemExt::createSpriteExtra(themeSpr, [this](auto) {
        cycleTheme();
        refreshLabels();
    });
    themeBtn->setPosition(ccp(272.f, 20.f));
    menu->addChild(themeBtn);

    auto imgSpr = ButtonSprite::create("Custom BG", 66, true, "bigFont.fnt", "GJ_button_02.png", 16.f, 0.28f);
    auto imgBtn = CCMenuItemExt::createSpriteExtra(imgSpr, [this](auto) {
        openCustomImagePicker();
    });
    imgBtn->setPosition(ccp(382.f, 20.f));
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

    state.buttonPos.x = std::clamp(state.buttonPos.x, 26.f, winSize.width - 26.f);
    state.buttonPos.y = std::clamp(state.buttonPos.y, 26.f, winSize.height - 26.f);

    float halfW = 234.f;
    float halfH = 171.f;
    state.windowPos.x = std::clamp(state.windowPos.x, halfW + 6.f, std::max(halfW + 6.f, winSize.width - halfW - 6.f));
    state.windowPos.y = std::clamp(state.windowPos.y, halfH + 6.f, std::max(halfH + 6.f, winSize.height - halfH - 6.f));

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
        clampPositionsToScreen();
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
    s_activeDrag = ActiveDrag::None;

    if (m_toggleBtn && m_toggleBtn->isVisible()) {
        if (m_toggleBtn->boundingBox().containsPoint(loc)) {
            s_activeDrag = ActiveDrag::Button;
            m_nodeStartPos = m_toggleBtn->getPosition();
            return true;
        }
    }

    if (m_panel && m_panel->isVisible() && m_headerBar) {
        CCPoint localInPanel = m_panel->convertToNodeSpace(loc);
        if (m_headerBar->boundingBox().containsPoint(localInPanel)) {
            s_activeDrag = ActiveDrag::Panel;
            m_nodeStartPos = m_panel->getPosition();
            return true;
        }
    }

    return false;
}

void MenuOverlay::ccTouchMoved(CCTouch* touch, CCEvent* event) {
    auto loc = this->convertTouchToNodeSpace(touch);
    auto delta = loc - m_touchStartPos;
    if (delta.getLength() > 6.0f) {
        m_hasMoved = true;
    }

    auto& state = ModState::get();
    if (s_activeDrag == ActiveDrag::Button) {
        state.buttonPos = m_nodeStartPos + delta;
        clampPositionsToScreen();
    } else if (s_activeDrag == ActiveDrag::Panel) {
        state.windowPos = m_nodeStartPos + delta;
        clampPositionsToScreen();
    }
}

void MenuOverlay::ccTouchEnded(CCTouch* touch, CCEvent* event) {
    if (s_activeDrag == ActiveDrag::Button && !m_hasMoved) {
        togglePanel();
    }
    s_activeDrag = ActiveDrag::None;
}

void MenuOverlay::ccTouchCancelled(CCTouch* touch, CCEvent* event) {
    (void)touch;
    (void)event;
    s_activeDrag = ActiveDrag::None;
}

