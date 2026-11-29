#include "HudOverlay.hpp"
#include "ModState.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>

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
    m_cheatDot->setPosition(ccp(hudX + 6.f, hudY - 4.f));
    this->addChild(m_cheatDot, 90);

    m_fpsLabel = CCLabelBMFont::create("FPS: 60", "bigFont.fnt");
    m_fpsLabel->setAnchorPoint({ 0.f, 1.f });
    m_fpsLabel->setScale(0.30f);
    m_fpsLabel->setPosition(ccp(hudX + 18.f, hudY));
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
            m_cheatDot->clear();
            bool cheating = state.isCheating();
            ccColor4F fillColor = cheating
                ? ccColor4F{ 1.00f, 0.16f, 0.20f, 1.00f }
                : ccColor4F{ 0.16f, 1.00f, 0.38f, 1.00f };
            ccColor4F borderColor = cheating
                ? ccColor4F{ 1.00f, 0.65f, 0.68f, 1.00f }
                : ccColor4F{ 0.68f, 1.00f, 0.78f, 1.00f };

            constexpr int SEGMENTS = 32;
            constexpr float RADIUS = 6.0f;
            CCPoint verts[SEGMENTS];
            for (int i = 0; i < SEGMENTS; ++i) {
                float angle = (2.0f * static_cast<float>(M_PI) * static_cast<float>(i)) / static_cast<float>(SEGMENTS);
                verts[i] = ccp(std::cos(angle) * RADIUS, std::sin(angle) * RADIUS);
            }
            m_cheatDot->drawPolygon(verts, SEGMENTS, fillColor, 1.25f, borderColor);
        }
    }
}

