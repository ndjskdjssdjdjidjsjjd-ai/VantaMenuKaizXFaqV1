#include "CheatIndicator.hpp"
#include "ModState.hpp"
#include <cmath>
#include <vector>

using namespace geode::prelude;

CheatIndicator* CheatIndicator::create() {
    auto ret = new CheatIndicator();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool CheatIndicator::init() {
    if (!CCNode::init()) return false;

    m_dotNode = CCDrawNode::create();
    this->addChild(m_dotNode);

    this->scheduleUpdate();
    return true;
}

void CheatIndicator::drawCirclePoly(float radius, const ccColor4F& fill, const ccColor4F& border) {
    if (!m_dotNode) return;

    constexpr int SEGMENTS = 36;
    std::vector<CCPoint> verts;
    verts.reserve(SEGMENTS);

    for (int i = 0; i < SEGMENTS; ++i) {
        float angle = (2.0f * static_cast<float>(M_PI) * static_cast<float>(i)) / static_cast<float>(SEGMENTS);
        verts.push_back(ccp(std::cos(angle) * radius, std::sin(angle) * radius));
    }

    (void)border;
    m_dotNode->drawPolygon(verts.data(), SEGMENTS, fill, 0.f, { 0.f, 0.f, 0.f, 0.f });
}

void CheatIndicator::redraw(bool cheating) {
    if (!m_dotNode) return;
    m_dotNode->clear();

    ccColor4F fillColor = cheating
        ? ccColor4F{ 1.00f, 0.16f, 0.22f, 1.00f }
        : ccColor4F{ 0.16f, 1.00f, 0.38f, 1.00f };

    drawCirclePoly(6.5f, fillColor, fillColor);
}

void CheatIndicator::update(float dt) {
    auto& state = ModState::get();

    bool visible = state.cheatIndicator;
    this->setVisible(visible);
    if (!visible) {
        m_lastVisible = false;
        return;
    }

    bool cheating = state.isCheating();
    int curState = cheating ? 1 : 0;

    if (!m_lastVisible || curState != m_lastState) {
        redraw(cheating);
        m_lastState = curState;
        m_lastVisible = true;
    }
}
