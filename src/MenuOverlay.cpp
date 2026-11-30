#include "MenuOverlay.hpp"
#include "HudOverlay.hpp"
#include "MenuBackgrounds.hpp"
#include "ModState.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

using namespace geode::prelude;

namespace {
    constexpr float PANEL_W = 376.f;
    constexpr float PANEL_H = 258.f;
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
        state.buttonPos = ccp(46.f, winSize.height * 0.56f);
    }

    if (state.windowPos.x <= 0.f || state.windowPos.y <= 0.f) {
        state.windowPos = ccp(winSize.width * 0.5f, winSize.height * 0.5f);
    }

    // 1. Circular Floating VM Button (bigger touch target & text)
    m_toggleBtn = CCNode::create();
    m_toggleBtn->setContentSize({ 46.f, 46.f });
    m_toggleBtn->setAnchorPoint({ 0.5f, 0.5f });
    m_toggleBtn->setPosition(state.buttonPos);

    auto circleDraw = CCDrawNode::create();
    constexpr int SEG = 36;
    CCPoint outerPts[SEG];
    CCPoint innerPts[SEG];
    for (int i = 0; i < SEG; ++i) {
        float a = (2.0f * static_cast<float>(M_PI) * static_cast<float>(i)) / static_cast<float>(SEG);
        outerPts[i] = ccp(23.f + std::cos(a) * 21.5f, 23.f + std::sin(a) * 21.5f);
        innerPts[i] = ccp(23.f + std::cos(a) * 18.5f, 23.f + std::sin(a) * 18.5f);
    }
    circleDraw->drawPolygon(outerPts, SEG, { 0.35f, 0.92f, 1.00f, 0.98f }, 0.f, { 0.f, 0.f, 0.f, 0.f });
    circleDraw->drawPolygon(innerPts, SEG, { 0.10f, 0.08f, 0.24f, 0.98f }, 0.f, { 0.f, 0.f, 0.f, 0.f });
    m_toggleBtn->addChild(circleDraw, 1);

    auto btnText = CCLabelBMFont::create("VM", "goldFont.fnt");
    btnText->setScale(0.56f);
    btnText->setPosition(ccp(23.f, 23.5f));
    m_toggleBtn->addChild(btnText, 2);
    this->addChild(m_toggleBtn, 100);

    // 2. Top-Left Live HUD Overlay
    this->addChild(HudOverlay::create(), 90);

    // 3. Stylish Movable 376x258 Panel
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

    if (m_panel) {
        m_panel->removeFromParentAndCleanup(true);
        m_panel = nullptr;
    }

    m_panel = CCLayerColor::create({ 12, 11, 24, 252 }, PANEL_W, PANEL_H);
    m_panel->ignoreAnchorPointForPosition(false);
    m_panel->setAnchorPoint({ 0.5f, 0.5f });
    m_panel->setPosition(state.windowPos);
    m_panel->setVisible(state.menuOpen);

    auto innerTint = CCLayerColor::create({ 22, 18, 40, 220 }, PANEL_W - 8.f, PANEL_H - 28.f);
    innerTint->setPosition(ccp(4.f, 4.f));
    m_panel->addChild(innerTint, 1);

    auto border = CCDrawNode::create();
    ccColor4F cyanEdge = { 0.30f, 0.92f, 1.00f, 0.96f };
    ccColor4F magentaEdge = { 0.85f, 0.32f, 0.95f, 0.96f };
    border->drawSegment(ccp(2.f, 2.f), ccp(PANEL_W - 2.f, 2.f), 1.6f, magentaEdge);
    border->drawSegment(ccp(PANEL_W - 2.f, 2.f), ccp(PANEL_W - 2.f, PANEL_H - 2.f), 1.6f, cyanEdge);
    border->drawSegment(ccp(PANEL_W - 2.f, PANEL_H - 2.f), ccp(2.f, PANEL_H - 2.f), 1.6f, magentaEdge);
    border->drawSegment(ccp(2.f, PANEL_H - 2.f), ccp(2.f, 2.f), 1.6f, cyanEdge);
    border->drawSegment(ccp(180.f, 50.f), ccp(180.f, PANEL_H - 26.f), 1.0f, { 0.45f, 0.45f, 0.85f, 0.45f });
    m_panel->addChild(border, 10);

    m_headerBar = CCNode::create();
    m_headerBar->setContentSize({ PANEL_W - 6.f, 22.f });
    m_headerBar->setPosition(ccp(3.f, PANEL_H - 25.f));

    auto headerBg = CCLayerColor::create({ 56, 18, 98, 255 }, PANEL_W - 6.f, 22.f);
    m_headerBar->addChild(headerBg);

    auto headerAccent = CCLayerColor::create({ 0, 210, 255, 220 }, PANEL_W - 6.f, 2.f);
    headerAccent->setPosition(ccp(0.f, 0.f));
    m_headerBar->addChild(headerAccent, 1);

    auto title = CCLabelBMFont::create("VANTAMENU  KAIZ x FAQ", "goldFont.fnt");
    title->setScale(0.42f);
    title->setPosition(ccp((PANEL_W - 6.f) * 0.5f, 11.5f));
    m_headerBar->addChild(title, 2);
    m_panel->addChild(m_headerBar, 2);

    auto menu = CCMenu::create();
    menu->setPosition(ccp(0.f, 0.f));
    menu->setTouchPriority(-490);
    m_panel->addChild(menu, 5);

    auto addToggle = [&](const char* name, bool* target, float btnX, float y, float labelGap, float textScale, float btnScale = 0.24f) {
        auto offSpr = ButtonSprite::create("OFF", 22, true, "bigFont.fnt", "GJ_button_06.png", 14.f, btnScale);
        auto onSpr = ButtonSprite::create("ON", 22, true, "bigFont.fnt", "GJ_button_01.png", 14.f, btnScale);

        auto toggler = CCMenuItemExt::createToggler(offSpr, onSpr, [target](CCMenuItemToggler* sender) {
            *target = !sender->isToggled();
        });
        toggler->toggle(*target);
        toggler->setPosition(ccp(btnX, y));
        menu->addChild(toggler);

        auto lbl = CCLabelBMFont::create(name, "chatFont.fnt");
        lbl->setAnchorPoint({ 0.f, 0.5f });
        lbl->setScale(textScale);
        lbl->setPosition(ccp(btnX + labelGap, y));
        m_panel->addChild(lbl, 4);
    };

    // Left column toggles (cleanly spaced by 19px)
    addToggle("Noclip", &state.noclip, 26.f, 215.f, 18.f, 0.40f);
    addToggle("No Orb Death", &state.noOrbDeath, 26.f, 196.f, 18.f, 0.40f);
    addToggle("Unlock Icons", &state.unlockIcons, 26.f, 177.f, 18.f, 0.40f);
    addToggle("Copy Level", &state.copyLevel, 26.f, 158.f, 18.f, 0.40f);
    addToggle("Auto Song DL", &state.autoSongDownload, 26.f, 139.f, 18.f, 0.40f);
    addToggle("Cheat Dot", &state.cheatIndicator, 26.f, 120.f, 18.f, 0.40f);

    // Right top section: Hitbox & Clicks
    auto hbHeader = CCLabelBMFont::create("[ HITBOX & CLICKS ]", "goldFont.fnt");
    hbHeader->setAnchorPoint({ 0.f, 0.5f });
    hbHeader->setScale(0.34f);
    hbHeader->setPosition(ccp(190.f, 215.f));
    m_panel->addChild(hbHeader, 4);

    addToggle("Hitbox Trail", &state.hitboxTrail, 194.f, 196.f, 18.f, 0.40f);
    addToggle("Trail On Death", &state.trailOnDeath, 194.f, 177.f, 18.f, 0.40f);
    addToggle("Click Hold", &state.clickHold, 194.f, 158.f, 18.f, 0.40f);
    addToggle("Hold Click", &state.holdClick, 194.f, 139.f, 18.f, 0.40f);

    // Right middle section: Macro Bot
    auto macroHeader = CCLabelBMFont::create("[ MACRO BOT ]", "goldFont.fnt");
    macroHeader->setAnchorPoint({ 0.f, 0.5f });
    macroHeader->setScale(0.34f);
    macroHeader->setPosition(ccp(190.f, 120.f));
    m_panel->addChild(macroHeader, 4);

    auto recSpr = ButtonSprite::create("Rec", 26, true, "bigFont.fnt", "GJ_button_06.png", 14.f, 0.24f);
    auto recBtn = CCMenuItemExt::createSpriteExtra(recSpr, [this](auto) {
        auto& st = ModState::get();
        st.macroRecording = !st.macroRecording;
        if (st.macroRecording) {
            st.macroPlaying = false;
            st.macroEvents.clear();
            st.macroElapsed = 0.0;
            st.macroCursor = 0;
        }
        refreshLabels();
    });
    recBtn->setPosition(ccp(202.f, 99.f));
    menu->addChild(recBtn);

    auto playSpr = ButtonSprite::create("Play", 28, true, "bigFont.fnt", "GJ_button_01.png", 14.f, 0.24f);
    auto playBtn = CCMenuItemExt::createSpriteExtra(playSpr, [this](auto) {
        auto& st = ModState::get();
        st.macroRecording = false;
        st.macroPlaying = !st.macroPlaying;
        st.macroElapsed = 0.0;
        st.macroCursor = 0;
        refreshLabels();
    });
    playBtn->setPosition(ccp(242.f, 99.f));
    menu->addChild(playBtn);

    auto clrSpr = ButtonSprite::create("Clr", 26, true, "bigFont.fnt", "GJ_button_04.png", 14.f, 0.24f);
    auto clrBtn = CCMenuItemExt::createSpriteExtra(clrSpr, [this](auto) {
        auto& st = ModState::get();
        st.macroRecording = false;
        st.macroPlaying = false;
        st.macroEvents.clear();
        st.macroElapsed = 0.0;
        st.macroCursor = 0;
        refreshLabels();
    });
    clrBtn->setPosition(ccp(282.f, 99.f));
    menu->addChild(clrBtn);

    m_spLabel = CCLabelBMFont::create("M:0", "chatFont.fnt");
    m_spLabel->setAnchorPoint({ 0.f, 0.5f });
    m_spLabel->setScale(0.37f);
    m_spLabel->setPosition(ccp(308.f, 99.f));
    m_panel->addChild(m_spLabel, 4);

    // HUD toggles row
    addToggle("FPS", &state.showFpsLabel, 26.f, 99.f, 16.f, 0.37f, 0.22f);
    addToggle("CPS", &state.showCpsLabel, 82.f, 99.f, 16.f, 0.37f, 0.22f);
    addToggle("Acc", &state.showNoclipAccLabel, 138.f, 99.f, 16.f, 0.37f, 0.22f);

    auto addNumberInput = [&](int tag, const char* placeholder, float x, float y, float w, CCTextInputNode** outInput) {
        auto boxBg = CCLayerColor::create({ 32, 24, 56, 255 }, w, 15.f);
        boxBg->ignoreAnchorPointForPosition(false);
        boxBg->setAnchorPoint({ 0.5f, 0.5f });
        boxBg->setPosition(ccp(x, y));
        m_panel->addChild(boxBg, 3);

        auto input = CCTextInputNode::create(w, 16.f, placeholder, "bigFont.fnt");
        input->setPosition(ccp(x, y));
        input->setScale(0.38f);
        input->setAllowedChars("0123456789");
        input->setMaxLabelLength(4);
        input->setDelegate(this);
        input->setTag(tag);
        input->setTouchPriority(-600);
        m_panel->addChild(input, 7);
        *outInput = input;
    };

    // Trail frames row
    m_trailMaxLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_trailMaxLabel->setAnchorPoint({ 0.f, 0.5f });
    m_trailMaxLabel->setScale(0.38f);
    m_trailMaxLabel->setPosition(ccp(14.f, 78.f));
    m_panel->addChild(m_trailMaxLabel, 4);
    addNumberInput(1, "240", 146.f, 78.f, 44.f, &m_trailMaxInput);
    m_trailMaxInput->setString(fmt::format("{}", state.maxTrailFrames).c_str());

    // Color inputs row (evenly aligned across x = 14..364)
    m_outColLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_outColLabel->setAnchorPoint({ 0.f, 0.5f });
    m_outColLabel->setScale(0.37f);
    m_outColLabel->setPosition(ccp(14.f, 58.f));
    m_panel->addChild(m_outColLabel, 4);
    addNumberInput(3, "1-8", 104.f, 58.f, 24.f, &m_outColInput);
    m_outColInput->setString(fmt::format("{}", state.hitboxColorIdx + 1).c_str());

    m_inColLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_inColLabel->setAnchorPoint({ 0.f, 0.5f });
    m_inColLabel->setScale(0.37f);
    m_inColLabel->setPosition(ccp(134.f, 58.f));
    m_panel->addChild(m_inColLabel, 4);
    addNumberInput(4, "1-8", 226.f, 58.f, 24.f, &m_inColInput);
    m_inColInput->setString(fmt::format("{}", state.holdHitboxColorIdx + 1).c_str());

    m_trailColLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_trailColLabel->setAnchorPoint({ 0.f, 0.5f });
    m_trailColLabel->setScale(0.37f);
    m_trailColLabel->setPosition(ccp(256.f, 58.f));
    m_panel->addChild(m_trailColLabel, 4);
    addNumberInput(2, "1-8", 348.f, 58.f, 24.f, &m_trailColInput);
    m_trailColInput->setString(fmt::format("{}", state.trailColorIdx + 1).c_str());

    // Stepper row (3 evenly spaced groups: x 24..116, 142..234, 260..352)
    auto addStepper = [&](float minusX, float plusX, float y, CCLabelBMFont** outLbl, auto onMinus, auto onPlus) {
        auto minusSpr = ButtonSprite::create("-", 14, true, "bigFont.fnt", "GJ_button_06.png", 12.f, 0.25f);
        auto plusSpr = ButtonSprite::create("+", 14, true, "bigFont.fnt", "GJ_button_01.png", 12.f, 0.25f);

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

    addStepper(24.f, 116.f, 36.f, &m_speedValLabel,
        [&]() { state.speed = std::max(0.1f, std::round((state.speed - 0.1f) * 10.f) / 10.f); },
        [&]() { state.speed = std::min(5.0f, std::round((state.speed + 0.1f) * 10.f) / 10.f); }
    );
    addStepper(142.f, 234.f, 36.f, &m_fpsValLabel,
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
    addStepper(260.f, 352.f, 36.f, &m_respawnValLabel,
        [&]() { state.respawnTime = std::max(0.0f, std::round((state.respawnTime - 0.1f) * 10.f) / 10.f); },
        [&]() { state.respawnTime = std::min(5.0f, std::round((state.respawnTime + 0.1f) * 10.f) / 10.f); }
    );

    // Bottom bar: fixed inside y = 14, never overflowing right edge
    m_themeValLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_themeValLabel->setAnchorPoint({ 0.f, 0.5f });
    m_themeValLabel->setScale(0.37f);
    m_themeValLabel->setPosition(ccp(14.f, 14.f));
    m_panel->addChild(m_themeValLabel, 4);

    auto themeSpr = ButtonSprite::create("Theme", 44, true, "bigFont.fnt", "GJ_button_05.png", 12.f, 0.23f);
    auto themeBtn = CCMenuItemExt::createSpriteExtra(themeSpr, [this](auto) {
        cycleTheme();
        refreshLabels();
    });
    themeBtn->setPosition(ccp(236.f, 14.f));
    menu->addChild(themeBtn);

    auto imgSpr = ButtonSprite::create("Custom BG", 52, true, "bigFont.fnt", "GJ_button_02.png", 12.f, 0.23f);
    auto imgBtn = CCMenuItemExt::createSpriteExtra(imgSpr, [this](auto) {
        openCustomImagePicker();
    });
    imgBtn->setPosition(ccp(322.f, 14.f));
    menu->addChild(imgBtn);

    refreshLabels();
    this->addChild(m_panel, 101);
}

void MenuOverlay::buildPanel() {
    auto& state = ModState::get();

    m_panel = CCLayerColor::create({ 12, 11, 24, 252 }, PANEL_W, PANEL_H);
    m_panel->ignoreAnchorPointForPosition(false);
    m_panel->setAnchorPoint({ 0.5f, 0.5f });
    m_panel->setPosition(state.windowPos);
    m_panel->setVisible(state.menuOpen);

    // Subtle inner tint & stylized dual-tone border
    auto innerTint = CCLayerColor::create({ 22, 18, 40, 220 }, PANEL_W - 8.f, PANEL_H - 28.f);
    innerTint->setPosition(ccp(4.f, 4.f));
    m_panel->addChild(innerTint, 1);

    auto border = CCDrawNode::create();
    ccColor4F cyanEdge = { 0.30f, 0.92f, 1.00f, 0.96f };
    ccColor4F magentaEdge = { 0.85f, 0.32f, 0.95f, 0.96f };
    border->drawSegment(ccp(2.f, 2.f), ccp(PANEL_W - 2.f, 2.f), 1.6f, magentaEdge);
    border->drawSegment(ccp(PANEL_W - 2.f, 2.f), ccp(PANEL_W - 2.f, PANEL_H - 2.f), 1.6f, cyanEdge);
    border->drawSegment(ccp(PANEL_W - 2.f, PANEL_H - 2.f), ccp(2.f, PANEL_H - 2.f), 1.6f, magentaEdge);
    border->drawSegment(ccp(2.f, PANEL_H - 2.f), ccp(2.f, 2.f), 1.6f, cyanEdge);
    border->drawSegment(ccp(PANEL_W * 0.5f - 10.f, 48.f), ccp(PANEL_W * 0.5f - 10.f, PANEL_H - 26.f), 1.0f, { 0.45f, 0.45f, 0.85f, 0.45f });
    m_panel->addChild(border, 10);

    m_headerBar = CCNode::create();
    m_headerBar->setContentSize({ PANEL_W - 6.f, 22.f });
    m_headerBar->setPosition(ccp(3.f, PANEL_H - 25.f));

    auto headerBg = CCLayerColor::create({ 56, 18, 98, 255 }, PANEL_W - 6.f, 22.f);
    m_headerBar->addChild(headerBg);

    auto headerAccent = CCLayerColor::create({ 0, 210, 255, 220 }, PANEL_W - 6.f, 2.f);
    headerAccent->setPosition(ccp(0.f, 0.f));
    m_headerBar->addChild(headerAccent, 1);

    auto title = CCLabelBMFont::create("VANTAMENU  KAIZ x FAQ", "goldFont.fnt");
    title->setScale(0.42f);
    title->setPosition(ccp((PANEL_W - 6.f) * 0.5f, 11.5f));
    m_headerBar->addChild(title, 2);
    m_panel->addChild(m_headerBar, 2);

    auto menu = CCMenu::create();
    menu->setPosition(ccp(0.f, 0.f));
    menu->setTouchPriority(-490);
    m_panel->addChild(menu, 5);

    auto addToggle = [&](const char* name, bool* target, float x, float y, float labelGap, float textScale, float btnScale = 0.25f) {
        auto offSpr = ButtonSprite::create("OFF", 24, true, "bigFont.fnt", "GJ_button_06.png", 15.f, btnScale);
        auto onSpr = ButtonSprite::create("ON", 24, true, "bigFont.fnt", "GJ_button_01.png", 15.f, btnScale);

        auto toggler = CCMenuItemExt::createToggler(offSpr, onSpr, [target](CCMenuItemToggler* sender) {
            *target = sender->isToggled();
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

    addToggle("Noclip", &state.noclip, 24.f, 216.f, 20.f, 0.42f);
    addToggle("No Orb Death", &state.noOrbDeath, 24.f, 196.f, 20.f, 0.42f);
    addToggle("Unlock Icons", &state.unlockIcons, 24.f, 176.f, 20.f, 0.42f);
    addToggle("Copy Level", &state.copyLevel, 24.f, 156.f, 20.f, 0.42f);
    addToggle("Auto Song DL", &state.autoSongDownload, 24.f, 136.f, 20.f, 0.42f);
    addToggle("Cheat Dot", &state.cheatIndicator, 24.f, 116.f, 20.f, 0.42f);

    auto hbHeader = CCLabelBMFont::create("[ HITBOX & CLICKS ]", "goldFont.fnt");
    hbHeader->setAnchorPoint({ 0.f, 0.5f });
    hbHeader->setScale(0.34f);
    hbHeader->setPosition(ccp(184.f, 216.f));
    m_panel->addChild(hbHeader, 4);

    addToggle("Hitbox Trail", &state.hitboxTrail, 190.f, 196.f, 20.f, 0.42f);
    addToggle("Trail On Death", &state.trailOnDeath, 190.f, 176.f, 20.f, 0.42f);
    addToggle("Click Hold", &state.clickHold, 190.f, 156.f, 20.f, 0.42f);
    addToggle("Hold Click", &state.holdClick, 190.f, 136.f, 20.f, 0.42f);

    auto macroHeader = CCLabelBMFont::create("[ MACRO BOT ]", "goldFont.fnt");
    macroHeader->setAnchorPoint({ 0.f, 0.5f });
    macroHeader->setScale(0.34f);
    macroHeader->setPosition(ccp(184.f, 116.f));
    m_panel->addChild(macroHeader, 4);

    auto recSpr = ButtonSprite::create("Rec", 30, true, "bigFont.fnt", "GJ_button_06.png", 15.f, 0.25f);
    auto recBtn = CCMenuItemExt::createSpriteExtra(recSpr, [this](auto) {
        auto& st = ModState::get();
        st.macroRecording = !st.macroRecording;
        if (st.macroRecording) {
            st.macroPlaying = false;
            st.macroEvents.clear();
            st.macroElapsed = 0.0;
            st.macroCursor = 0;
        }
        refreshLabels();
    });
    recBtn->setPosition(ccp(196.f, 96.f));
    menu->addChild(recBtn);

    auto playSpr = ButtonSprite::create("Play", 32, true, "bigFont.fnt", "GJ_button_01.png", 15.f, 0.25f);
    auto playBtn = CCMenuItemExt::createSpriteExtra(playSpr, [this](auto) {
        auto& st = ModState::get();
        st.macroRecording = false;
        st.macroPlaying = !st.macroPlaying;
        st.macroElapsed = 0.0;
        st.macroCursor = 0;
        refreshLabels();
    });
    playBtn->setPosition(ccp(240.f, 96.f));
    menu->addChild(playBtn);

    auto clrSpr = ButtonSprite::create("Clr", 30, true, "bigFont.fnt", "GJ_button_04.png", 15.f, 0.25f);
    auto clrBtn = CCMenuItemExt::createSpriteExtra(clrSpr, [this](auto) {
        auto& st = ModState::get();
        st.macroRecording = false;
        st.macroPlaying = false;
        st.macroEvents.clear();
        st.macroElapsed = 0.0;
        st.macroCursor = 0;
        refreshLabels();
    });
    clrBtn->setPosition(ccp(284.f, 96.f));
    menu->addChild(clrBtn);

    m_spLabel = CCLabelBMFont::create("M:0", "chatFont.fnt");
    m_spLabel->setAnchorPoint({ 0.f, 0.5f });
    m_spLabel->setScale(0.39f);
    m_spLabel->setPosition(ccp(312.f, 96.f));
    m_panel->addChild(m_spLabel, 4);

    addToggle("FPS", &state.showFpsLabel, 24.f, 95.f, 17.f, 0.39f, 0.23f);
    addToggle("CPS", &state.showCpsLabel, 84.f, 95.f, 17.f, 0.39f, 0.23f);
    addToggle("Acc", &state.showNoclipAccLabel, 144.f, 95.f, 17.f, 0.39f, 0.23f);

    auto addNumberInput = [&](int tag, const char* placeholder, float x, float y, float w, CCTextInputNode** outInput) {
        auto boxBg = CCLayerColor::create({ 32, 24, 56, 255 }, w, 16.f);
        boxBg->ignoreAnchorPointForPosition(false);
        boxBg->setAnchorPoint({ 0.5f, 0.5f });
        boxBg->setPosition(ccp(x, y));
        m_panel->addChild(boxBg, 3);

        auto input = CCTextInputNode::create(w, 17.f, placeholder, "bigFont.fnt");
        input->setPosition(ccp(x, y));
        input->setScale(0.39f);
        input->setAllowedChars("0123456789");
        input->setMaxLabelLength(4);
        input->setDelegate(this);
        input->setTag(tag);
        input->setTouchPriority(-600);
        m_panel->addChild(input, 7);
        *outInput = input;
    };

    m_trailMaxLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_trailMaxLabel->setAnchorPoint({ 0.f, 0.5f });
    m_trailMaxLabel->setScale(0.40f);
    m_trailMaxLabel->setPosition(ccp(12.f, 75.f));
    m_panel->addChild(m_trailMaxLabel, 4);
    addNumberInput(1, "240", 142.f, 75.f, 48.f, &m_trailMaxInput);
    m_trailMaxInput->setString(fmt::format("{}", state.maxTrailFrames).c_str());

    m_outColLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_outColLabel->setAnchorPoint({ 0.f, 0.5f });
    m_outColLabel->setScale(0.39f);
    m_outColLabel->setPosition(ccp(12.f, 55.f));
    m_panel->addChild(m_outColLabel, 4);
    addNumberInput(3, "1-8", 106.f, 55.f, 26.f, &m_outColInput);
    m_outColInput->setString(fmt::format("{}", state.hitboxColorIdx + 1).c_str());

    m_inColLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_inColLabel->setAnchorPoint({ 0.f, 0.5f });
    m_inColLabel->setScale(0.39f);
    m_inColLabel->setPosition(ccp(136.f, 55.f));
    m_panel->addChild(m_inColLabel, 4);
    addNumberInput(4, "1-8", 230.f, 55.f, 26.f, &m_inColInput);
    m_inColInput->setString(fmt::format("{}", state.holdHitboxColorIdx + 1).c_str());

    m_trailColLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_trailColLabel->setAnchorPoint({ 0.f, 0.5f });
    m_trailColLabel->setScale(0.39f);
    m_trailColLabel->setPosition(ccp(260.f, 55.f));
    m_panel->addChild(m_trailColLabel, 4);
    addNumberInput(2, "1-8", 352.f, 55.f, 26.f, &m_trailColInput);
    m_trailColInput->setString(fmt::format("{}", state.trailColorIdx + 1).c_str());

    auto addStepper = [&](float minusX, float plusX, float y, CCLabelBMFont** outLbl, auto onMinus, auto onPlus) {
        auto minusSpr = ButtonSprite::create("-", 16, true, "bigFont.fnt", "GJ_button_06.png", 13.f, 0.27f);
        auto plusSpr = ButtonSprite::create("+", 16, true, "bigFont.fnt", "GJ_button_01.png", 13.f, 0.27f);

        auto minusBtn = CCMenuItemExt::createSpriteExtra(minusSpr, [this, onMinus](auto) {
            onMinus();
            refreshLabels();
        });
        minusBtn->setPosition(ccp(minusX, y));
        menu->addChild(minusBtn);

        *outLbl = CCLabelBMFont::create("", "chatFont.fnt");
        (*outLbl)->setScale(0.39f);
        (*outLbl)->setPosition(ccp((minusX + plusX) * 0.5f, y));
        m_panel->addChild(*outLbl, 4);

        auto plusBtn = CCMenuItemExt::createSpriteExtra(plusSpr, [this, onPlus](auto) {
            onPlus();
            refreshLabels();
        });
        plusBtn->setPosition(ccp(plusX, y));
        menu->addChild(plusBtn);
    };

    addStepper(24.f, 114.f, 34.f, &m_speedValLabel,
        [&]() { state.speed = std::max(0.1f, std::round((state.speed - 0.1f) * 10.f) / 10.f); },
        [&]() { state.speed = std::min(5.0f, std::round((state.speed + 0.1f) * 10.f) / 10.f); }
    );
    addStepper(144.f, 234.f, 34.f, &m_fpsValLabel,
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
    addStepper(264.f, 354.f, 34.f, &m_respawnValLabel,
        [&]() { state.respawnTime = std::max(0.0f, std::round((state.respawnTime - 0.1f) * 10.f) / 10.f); },
        [&]() { state.respawnTime = std::min(5.0f, std::round((state.respawnTime + 0.1f) * 10.f) / 10.f); }
    );

    m_themeValLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_themeValLabel->setAnchorPoint({ 0.f, 0.5f });
    m_themeValLabel->setScale(0.39f);
    m_themeValLabel->setPosition(ccp(12.f, 14.f));
    m_panel->addChild(m_themeValLabel, 4);

    auto themeSpr = ButtonSprite::create("Theme", 52, true, "bigFont.fnt", "GJ_button_05.png", 13.f, 0.25f);
    auto themeBtn = CCMenuItemExt::createSpriteExtra(themeSpr, [this](auto) {
        cycleTheme();
        refreshLabels();
    });
    themeBtn->setPosition(ccp(236.f, 14.f));
    menu->addChild(themeBtn);

    auto imgSpr = ButtonSprite::create("Custom BG", 60, true, "bigFont.fnt", "GJ_button_02.png", 13.f, 0.25f);
    auto imgBtn = CCMenuItemExt::createSpriteExtra(imgSpr, [this](auto) {
        openCustomImagePicker();
    });
    imgBtn->setPosition(ccp(324.f, 14.f));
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

    if (m_speedValLabel) m_speedValLabel->setString(fmt::format("{:.1f}x", state.speed).c_str());
    if (m_fpsValLabel) m_fpsValLabel->setString(fmt::format("{}fps", state.targetFps).c_str());
    if (m_respawnValLabel) m_respawnValLabel->setString(fmt::format("R:{:.1f}s", state.respawnTime).c_str());
    if (m_trailMaxLabel) m_trailMaxLabel->setString(fmt::format("Trail Frames: {}/1000", state.maxTrailFrames).c_str());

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
        if (state.macroRecording) {
            m_spLabel->setString(fmt::format("REC({})", state.macroEvents.size()).c_str());
        } else if (state.macroPlaying) {
            m_spLabel->setString("PLAY");
        } else {
            m_spLabel->setString(fmt::format("M:{}", state.macroEvents.size()).c_str());
        }
    }
    if (m_themeValLabel) {
        auto theme = Mod::get()->getSettingValue<std::string>("bg-theme");
        m_themeValLabel->setString(fmt::format("BG: {}", theme).c_str());
    }
}

void MenuOverlay::switchStartPos(int delta) {
    (void)delta;
}

void MenuOverlay::clampPositionsToScreen() {
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    auto& state = ModState::get();

    state.buttonPos.x = std::clamp(state.buttonPos.x, 24.f, winSize.width - 24.f);
    state.buttonPos.y = std::clamp(state.buttonPos.y, 24.f, winSize.height - 24.f);

    float halfW = PANEL_W * 0.5f;
    float halfH = PANEL_H * 0.5f;
    state.windowPos.x = std::clamp(state.windowPos.x, halfW + 4.f, std::max(halfW + 4.f, winSize.width - halfW - 4.f));
    state.windowPos.y = std::clamp(state.windowPos.y, halfH + 4.f, std::max(halfH + 4.f, winSize.height - halfH - 4.f));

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
    applyMenuBackgroundSetting(themes[nextIdx]);
}

void MenuOverlay::openCustomImagePicker() {
    Mod::get()->setSettingValue<std::string>("bg-theme", std::string("Custom Image"));
    applyMenuBackgroundSetting("Custom Image");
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
    updateMenuBackgrounds(dt);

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

    (void)event;
    if (Mod::get()->getSettingValue<bool>("hide-menu-both-ways")) return false;

    auto loc = this->convertTouchToNodeSpace(touch);
    m_touchStartPos = loc;
    m_hasMoved = false;
    m_dragTarget = DragTarget::None;

    if (m_toggleBtn && m_toggleBtn->isVisible()) {
        CCPoint btnPos = m_toggleBtn->getPosition();
        float dx = loc.x - btnPos.x;
        float dy = loc.y - btnPos.y;
        if ((dx * dx + dy * dy) <= (28.f * 28.f)) {
            m_dragTarget = DragTarget::Button;
            m_nodeStartPos = btnPos;
            return true;
        }
    }

    if (m_panel && m_panel->isVisible() && m_headerBar) {
        CCPoint localInPanel = m_panel->convertToNodeSpace(loc);
        CCRect headerRect = m_headerBar->boundingBox();
        headerRect.origin.y -= 4.f;
        headerRect.size.height += 8.f;
                if (headerRect.containsPoint(localInPanel)) {
            m_dragTarget = DragTarget::Panel;
            m_nodeStartPos = m_panel->getPosition();
            return true;
        }
    }

    return false;
}

void MenuOverlay::ccTouchMoved(CCTouch* touch, CCEvent* event) {
    (void)event;
    if (m_dragTarget == DragTarget::None) return;

    auto loc = this->convertTouchToNodeSpace(touch);
    auto delta = loc - m_touchStartPos;
    if (delta.getLength() > 5.0f) {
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
    (void)touch;
    (void)event;
    if (m_dragTarget == DragTarget::Button && !m_hasMoved) {
        togglePanel();
    }
    m_dragTarget = DragTarget::None;
    m_hasMoved = false;
}

void MenuOverlay::ccTouchCancelled(CCTouch* touch, CCEvent* event) {
    (void)touch;
    (void)event;
    m_dragTarget = DragTarget::None;
    m_hasMoved = false;
}
