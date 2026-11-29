#include "HitboxTrail.hpp"
#include "ModState.hpp"
#include <algorithm>

using namespace geode::prelude;

HitboxTrail* HitboxTrail::create() {
    auto ret = new HitboxTrail();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool HitboxTrail::init() {
    if (!CCNode::init()) return false;

    m_drawNode = CCDrawNode::create();
    this->addChild(m_drawNode, 999);
    this->scheduleUpdate();
    return true;
}

void HitboxTrail::recordPlayer(PlayerObject* player) {
    if (!player) return;

    auto& state = ModState::get();
    size_t maxFrames = static_cast<size_t>(std::clamp(state.maxTrailFrames, 1, 1000));

    TrailSample sample;
    sample.pos = player->getPosition();
    sample.box = player->getObjectRect();

    m_samples.push_back(sample);
    while (m_samples.size() > maxFrames) {
        m_samples.pop_front();
    }
}

void HitboxTrail::onPlayerDeath(PlayerObject* player) {
    auto& state = ModState::get();
    if (!state.trailOnDeath && !state.hitboxTrail) return;

    if (player) {
        TrailSample sample;
        sample.pos = player->getPosition();
        sample.box = player->getObjectRect();
        m_samples.push_back(sample);

        size_t maxFrames = static_cast<size_t>(std::clamp(state.maxTrailFrames, 1, 1000));
        while (m_samples.size() > maxFrames) {
            m_samples.pop_front();
        }
    }

    m_frozenOnDeath = true;
    redraw();
}

void HitboxTrail::clearTrail() {
    m_samples.clear();
    m_frozenOnDeath = false;
    if (m_drawNode) {
        m_drawNode->clear();
    }
}

void HitboxTrail::update(float dt) {
    auto& state = ModState::get();
    auto playLayer = PlayLayer::get();

    if (!playLayer) {
        if (!m_samples.empty()) {
            clearTrail();
        }
        return;
    }

    size_t maxFrames = static_cast<size_t>(std::clamp(state.maxTrailFrames, 1, 1000));
    while (m_samples.size() > maxFrames) {
        m_samples.pop_front();
    }

    if (m_frozenOnDeath) {
        redraw();
        return;
    }

    if (!state.hitboxTrail && !state.trailOnDeath && !state.holdClick) {
        if (m_drawNode) m_drawNode->clear();
        return;
    }

    if (playLayer->m_player1) {
        TrailSample sample;
        sample.pos = playLayer->m_player1->getPosition();
        sample.box = playLayer->m_player1->getObjectRect();
        m_samples.push_back(sample);
        while (m_samples.size() > maxFrames) {
            m_samples.pop_front();
        }
    }

    if (state.hitboxTrail || state.holdClick) {
        redraw();
    } else if (m_drawNode) {
        m_drawNode->clear();
    }
}

void HitboxTrail::redraw() {
    if (!m_drawNode) return;
    m_drawNode->clear();

    auto& state = ModState::get();
    bool shouldDraw = state.hitboxTrail || state.holdClick || (m_frozenOnDeath && state.trailOnDeath);
    if (!shouldDraw || m_samples.empty()) return;

    const auto& presets = ModState::getColorPresets();
    ccColor4F trailCol = presets[std::clamp(state.trailColorIdx, 0, 7)].color;
    ccColor4F hitboxCol = presets[std::clamp(state.hitboxColorIdx, 0, 7)].color;
    ccColor4F holdBoxCol = presets[std::clamp(state.holdHitboxColorIdx, 0, 7)].color;

    auto playLayer = PlayLayer::get();
    bool isHolding = playLayer && playLayer->m_player1 && playLayer->m_player1->m_isHolding;
    ccColor4F activeBoxCol = (state.holdClick && isHolding) ? holdBoxCol : hitboxCol;

    size_t count = m_samples.size();
    for (size_t i = 0; i < count; ++i) {
        float t = static_cast<float>(i + 1) / static_cast<float>(count);
        ccColor4F segCol = { trailCol.r, trailCol.g, trailCol.b, std::max(0.20f, trailCol.a * t) };

        if (state.hitboxTrail && i + 1 < count) {
            m_drawNode->drawSegment(m_samples[i].pos, m_samples[i + 1].pos, 2.0f, segCol);
        }

        bool isLast = (i + 1 == count);
        int step = count > 250 ? 8 : (count > 80 ? 4 : 2);
        if (isLast || (static_cast<int>(i) % step == 0)) {
            const auto& r = m_samples[i].box;
            ccColor4F hbCol = { activeBoxCol.r, activeBoxCol.g, activeBoxCol.b, isLast ? 1.0f : (0.45f * t) };
            CCPoint bl = ccp(r.getMinX(), r.getMinY());
            CCPoint br = ccp(r.getMaxX(), r.getMinY());
            CCPoint tr = ccp(r.getMaxX(), r.getMaxY());
            CCPoint tl = ccp(r.getMinX(), r.getMaxY());

            float thick = isLast ? 1.8f : 1.0f;
            m_drawNode->drawSegment(bl, br, thick, hbCol);
            m_drawNode->drawSegment(br, tr, thick, hbCol);
            m_drawNode->drawSegment(tr, tl, thick, hbCol);
            m_drawNode->drawSegment(tl, bl, thick, hbCol);
        }
    }
}
