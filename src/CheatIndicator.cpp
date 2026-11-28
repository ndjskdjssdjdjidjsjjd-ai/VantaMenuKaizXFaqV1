#include "CheatIndicator.hpp"
#include "ModState.hpp"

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

void CheatIndicator::redraw(bool cheating) {
    if (!m_dotNode) return;
    m_dotNode->clear();

    ccColor4F fillColor = cheating
        ? ccColor4F{ 1.0f, 0.18f, 0.18f, 1.0f } // Red when cheats are active
        : ccColor4F{ 0.18f, 1.0f, 0.35f, 1.0f }; // Green when clean

    m_dotNode->drawDot(ccp(0.f, 0.f), 5.5f, fillColor);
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
