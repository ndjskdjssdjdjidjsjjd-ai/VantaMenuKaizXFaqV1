#include "MenuOverlay.hpp"
#include "HudOverlay.hpp"
#include "MenuBackgrounds.hpp"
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
        state.buttonPos = ccp(44.f, winSize.height * 0.56f);
    }

    if (state.windowPos.x <= 0.f || state.windowPos.y <= 0.f) {
        state.windowPos = ccp(winSize.width * 0.5f, winSize.height * 0.5f);
    }

    // 1. Circular Floating VM Button
    m_toggleBtn = CCNode::create();
    m_toggleBtn->setContentSize({ 38.f, 38.f });
    m_toggleBtn->setAnchorPoint({ 0.5f, 0.5f });
    m_toggleBtn->setPosition(state.buttonPos);

    auto circleDraw = CCDrawNode::create();
    constexpr int SEG = 36;
    CCPoint outerPts[SEG];
    CCPoint innerPts[SEG];
    for (int i = 0; i < SEG; ++i) {
        float a = (2.0f * static_cast<float>(M_PI) * static_cast<float>(i)) / static_cast<float>(SEG);
        outerPts[i] = ccp(19.f + std::cos(a) * 18.f, 19.f + std::sin(a) * 18.f);
        innerPts[i] = ccp(19.f + std::cos(a) * 15.5f, 19.f + std::sin(a) * 15.5f);
    }
    circleDraw->drawPolygon(outerPts, SEG, { 0.45f, 0.90f, 1.00f, 0.95f }, 0.f, { 0.f, 0.f, 0.f, 0.f });
    circleDraw->drawPolygon(innerPts, SEG, { 0.11f, 0.09f, 0.22f, 0.96f }, 0.f, { 0.f, 0.f, 0.f, 0.f });
    m_toggleBtn->addChild(circleDraw, 1);

    auto btnText = CCLabelBMFont::create("VM", "goldFont.fnt");
    btnText->setScale(0.45f);
    btnText->setPosition(ccp(19.f, 19.5f));
    m_toggleBtn->addChild(btnText, 2);
    this->addChild(m_toggleBtn, 100);

    // 2. Top-Left Live HUD Overlay
    this->addChild(HudOverlay::create(), 90);

    // 3. Smaller, Stylish, Movable Panel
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

    m_panel = CCLayerColor::create({ 14, 13, 26, 250 }, PANEL_W, PANEL_H);
    m_panel->ignoreAnchorPointForPosition(false);
    m_panel->setAnchorPoint({ 0.5f, 0.5f });
    m_panel->setPosition(state.windowPos);
    m_panel->setVisible(state.menuOpen);

    auto border = CCDrawNode::create();
    ccColor4F cyanEdge = { 0.35f, 0.90f, 1.00f, 0.92f };
    ccColor4F violetEdge = { 0.76f, 0.36f, 1.00f, 0.92f };
    border->drawSegment(ccp(2.f, 2.f), ccp(PANEL_W - 2.f, 2.f), 1.4f, violetEdge);
    border->drawSegment(ccp(PANEL_W - 2.f, 2.f), ccp(PANEL_W - 2.f, PANEL_H - 2.f), 1.4f, cyanEdge);
    border->drawSegment(ccp(PANEL_W - 2.f, PANEL_H - 2.f), ccp(2.f, PANEL_H - 2.f), 1.4f, violetEdge);
    border->drawSegment(ccp(2.f, PANEL_H - 2.f), ccp(2.f, 2.f), 1.4f, cyanEdge);
    m_panel->addChild(border, 10);

    m_headerBar = CCNode::create();
    m_headerBar->setContentSize({ PANEL_W - 6.f, 20.f });
    m_headerBar->setPosition(ccp(3.f, PANEL_H - 23.f));

    auto headerBg = CCLayerColor::create({ 44, 18, 82, 255 }, PANEL_W - 6.f, 20.f);
    m_headerBar->addChild(headerBg);

    auto title = CCLabelBMFont::create("VANTAMENU  KAIZ x FAQ", "goldFont.fnt");
    title->setScale(0.35f);
    title->setPosition(ccp((PANEL_W - 6.f) * 0.5f, 10.f));
    m_headerBar->addChild(title);
    m_panel->addChild(m_headerBar, 2);

    auto menu = CCMenu::create();
    menu->setPosition(ccp(0.f, 0.f));
    menu->setTouchPriority(-510);
    m_panel->addChild(menu, 5);

    auto addToggle = [&](const char* name, bool* target, float x, float y, float labelGap, float textScale, float btnScale = 0.22f) {
        auto offSpr = ButtonSprite::create("OFF", 22, true, "bigFont.fnt", "GJ_button_06.png", 14.f, btnScale);
        auto onSpr = ButtonSprite::create("ON", 22, true, "bigFont.fnt", "GJ_button_01.png", 14.f, btnScale);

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

    addToggle("Noclip", &state.noclip, 24.f, 218.f, 18.f, 0.37f);
    addToggle("No Orb Death", &state.noOrbDeath, 24.f, 198.f, 18.f, 0.37f);
    addToggle("Unlock Icons", &state.unlockIcons, 24.f, 178.f, 18.f, 0.37f);
    addToggle("Copy Level", &state.copyLevel, 24.f, 158.f, 18.f, 0.37f);
    addToggle("Auto Song DL", &state.autoSongDownload, 24.f, 138.f, 18.f, 0.37f);
    addToggle("Cheat Dot", &state.cheatIndicator, 24.f, 118.f, 18.f, 0.37f);

    auto hbHeader = CCLabelBMFont::create("[ HITBOX & CLICKS ]", "goldFont.fnt");
    hbHeader->setAnchorPoint({ 0.f, 0.5f });
    hbHeader->setScale(0.29f);
    hbHeader->setPosition(ccp(176.f, 218.f));
    m_panel->addChild(hbHeader, 4);

    addToggle("Hitbox Trail", &state.hitboxTrail, 184.f, 198.f, 18.f, 0.37f);
    addToggle("Trail On Death", &state.trailOnDeath, 184.f, 178.f, 18.f, 0.37f);
    addToggle("Click Hold", &state.clickHold, 184.f, 158.f, 18.f, 0.37f);
    addToggle("Hold Click", &state.holdClick, 184.f, 138.f, 18.f, 0.37f);

    auto macroHeader = CCLabelBMFont::create("[ MACRO BOT ]", "goldFont.fnt");
    macroHeader->setAnchorPoint({ 0.f, 0.5f });
    macroHeader->setScale(0.29f);
    macroHeader->setPosition(ccp(176.f, 118.f));
    m_panel->addChild(macroHeader, 4);

    auto recSpr = ButtonSprite::create("Rec", 28, true, "bigFont.fnt", "GJ_button_06.png", 14.f, 0.22f);
    auto recBtn = CCMenuItemExt::createSpriteExtra(recSpr, [this](auto) {
        auto& st = ModState::get();
        st.macroRecording = !st.macroRecording;
        if (st.macroRecording) {
            st.macroPlaying = false;
            st.macroEvents.clear();
            st.macroElapsed = 0.0;
        }
        refreshLabels();
    });
    recBtn->setPosition(ccp(192.f, 98.f));
    menu->addChild(recBtn);

    auto playSpr = ButtonSprite::create("Play", 30, true, "bigFont.fnt", "GJ_button_01.png", 14.f, 0.22f);
    auto playBtn = CCMenuItemExt::createSpriteExtra(playSpr, [this](auto) {
        auto& st = ModState::get();
        st.macroRecording = false;
        st.macroPlaying = !st.macroPlaying;
        st.macroElapsed = 0.0;
        st.macroCursor = 0;
        refreshLabels();
    });
    playBtn->setPosition(ccp(236.f, 98.f));
    menu->addChild(playBtn);

    auto clrSpr = ButtonSprite::create("Clr", 28, true, "bigFont.fnt", "GJ_button_04.png", 14.f, 0.22f);
    auto clrBtn = CCMenuItemExt::createSpriteExtra(clrSpr, [this](auto) {
        auto& st = ModState::get();
        st.macroRecording = false;
        st.macroPlaying = false;
        st.macroEvents.clear();
        st.macroElapsed = 0.0;
        st.macroCursor = 0;
        refreshLabels();
    });
    clrBtn->setPosition(ccp(280.f, 98.f));
    menu->addChild(clrBtn);

    m_spLabel = CCLabelBMFont::create("M:0", "chatFont.fnt");
    m_spLabel->setAnchorPoint({ 0.f, 0.5f });
    m_spLabel->setScale(0.34f);
    m_spLabel->setPosition(ccp(308.f, 98.f));
    m_panel->addChild(m_spLabel, 4);

    addToggle("FPS", &state.showFpsLabel, 24.f, 96.f, 15.f, 0.34f, 0.20f);
    addToggle("CPS", &state.showCpsLabel, 84.f, 96.f, 15.f, 0.34f, 0.20f);
    addToggle("Acc", &state.showNoclipAccLabel, 144.f, 96.f, 15.f, 0.34f, 0.20f);

    auto addNumberInput = [&](int tag, const char* placeholder, float x, float y, float w, CCTextInputNode** outInput) {
        auto boxBg = CCLayerColor::create({ 26, 20, 44, 255 }, w, 15.f);
        boxBg->ignoreAnchorPointForPosition(false);
        boxBg->setAnchorPoint({ 0.5f, 0.5f });
        boxBg->setPosition(ccp(x, y));
        m_panel->addChild(boxBg, 3);

        auto input = CCTextInputNode::create(w, 16.f, placeholder, "bigFont.fnt");
        input->setPosition(ccp(x, y));
        input->setScale(0.34f);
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
    m_trailMaxLabel->setScale(0.35f);
    m_trailMaxLabel->setPosition(ccp(14.f, 75.f));
    m_panel->addChild(m_trailMaxLabel, 4);
    addNumberInput(1, "240", 136.f, 75.f, 44.f, &m_trailMaxInput);
    m_trailMaxInput->setString(fmt::format("{}", state.maxTrailFrames).c_str());

    m_outColLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_outColLabel->setAnchorPoint({ 0.f, 0.5f });
    m_outColLabel->setScale(0.34f);
    m_outColLabel->setPosition(ccp(14.f, 55.f));
    m_panel->addChild(m_outColLabel, 4);
    addNumberInput(3, "1-8", 104.f, 55.f, 24.f, &m_outColInput);
    m_outColInput->setString(fmt::format("{}", state.hitboxColorIdx + 1).c_str());

    m_inColLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_inColLabel->setAnchorPoint({ 0.f, 0.5f });
    m_inColLabel->setScale(0.34f);
    m_inColLabel->setPosition(ccp(136.f, 55.f));
    m_panel->addChild(m_inColLabel, 4);
    addNumberInput(4, "1-8", 228.f, 55.f, 24.f, &m_inColInput);
    m_inColInput->setString(fmt::format("{}", state.holdHitboxColorIdx + 1).c_str());

    m_trailColLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_trailColLabel->setAnchorPoint({ 0.f, 0.5f });
    m_trailColLabel->setScale(0.34f);
    m_trailColLabel->setPosition(ccp(260.f, 55.f));
    m_panel->addChild(m_trailColLabel, 4);
    addNumberInput(2, "1-8", 352.f, 55.f, 24.f, &m_trailColInput);
    m_trailColInput->setString(fmt::format("{}", state.trailColorIdx + 1).c_str());

    auto addStepper = [&](float minusX, float plusX, float y, CCLabelBMFont** outLbl, auto onMinus, auto onPlus) {
        auto minusSpr = ButtonSprite::create("-", 14, true, "bigFont.fnt", "GJ_button_06.png", 12.f, 0.24f);
        auto plusSpr = ButtonSprite::create("+", 14, true, "bigFont.fnt", "GJ_button_01.png", 12.f, 0.24f);

        auto minusBtn = CCMenuItemExt::createSpriteExtra(minusSpr, [this, onMinus](auto) {
            onMinus();
            refreshLabels();
        });
        minusBtn->setPosition(ccp(minusX, y));
        menu->addChild(minusBtn);

        *outLbl = CCLabelBMFont::create("", "chatFont.fnt");
        (*outLbl)->setScale(0.34f);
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
    m_themeValLabel->setScale(0.34f);
    m_themeValLabel->setPosition(ccp(14.f, 14.f));
    m_panel->addChild(m_themeValLabel, 4);

    auto themeSpr = ButtonSprite::create("Theme", 48, true, "bigFont.fnt", "GJ_button_05.png", 12.f, 0.22f);
    auto themeBtn = CCMenuItemExt::createSpriteExtra(themeSpr, [this](auto) {
        cycleTheme();
        refreshLabels();
    });
    themeBtn->setPosition(ccp(236.f, 14.f));
    menu->addChild(themeBtn);

    auto imgSpr = ButtonSprite::create("Custom BG", 56, true, "bigFont.fnt", "GJ_button_02.png", 12.f, 0.22f);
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

    state.buttonPos.x = std::clamp(state.buttonPos.x, 22.f, winSize.width - 22.f);
    state.buttonPos.y = std::clamp(state.buttonPos.y, 22.f, winSize.height - 22.f);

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
    (void)event;
    auto loc = this->convertTouchToNodeSpace(touch);
    auto delta = loc - m_touchStartPos;
    if (delta.getLength() > 6.0f) {
        m_hasMoved = true;
    }

    auto& state = ModState::get();
    if (s_activeDrag == ActiveDrag::Button) {
        state.buttonPos = m_nodeStartPos + delta;
        clampPositionsToScreen();
        if (s_activeDrag == ActiveDrag::Button && !m_hasMoved) {
            
        state.windowPos = m_nodeStartPos + delta;
        clampPositionsToScreen();
    }
}

void MenuOverlay::ccTouchEnded(CCTouch* touch, CCEvent* event) {
    (void)touch;
    (void)event;
    if (s_activeD
void MenuOverlay::ccTouchEnded(CCTouch* touch, CCEvent* event) {
    (void)touch;
    (void)event;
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
