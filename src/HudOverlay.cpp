#include "HudOverlay.hpp"
#include "ModState.hpp"
#include <algorithm>
#include <chrono>

using namespace geode::prelude;

HudOverlay* HudOverlay::create() {
    auto ret = new HudOverlay();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool HudOverlay::init() {
    if (!CCNode::init()) return false;

    auto winSize = CCDirector::sharedDirector()->getWinSize();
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

    this->scheduleUpdate();
    return true;
}

void HudOverlay::update(float dt) {
    auto& state = ModState::get();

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
            const auto& presets = ModState::getColorPresets();
            ccColor4F trailCol = presets[std::clamp(state.trailColorIdx, 0, 7)].color;
            ccColor4F boxCol = presets[std::clamp(state.outsideHitboxColorIdx, 0, 7)].color;
            (void)trailCol;
            (void)boxCol;

            m_cheatDot->clear();
            ccColor4F dotColor = state.isCheating()
                ? ccColor4F{ 1.0f, 0.18f, 0.18f, 1.0f }
                : ccColor4F{ 0.18f, 1.0f, 0.35f, 1.0f };
            m_cheatDot->drawDot(ccp(0.f, 0.f), 5.5f, dotColor);
        }
    }
}
