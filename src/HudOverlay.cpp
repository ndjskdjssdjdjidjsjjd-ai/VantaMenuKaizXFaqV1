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
    this->addChild(m_drawNode);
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
        recordPlayer(player);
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

    if (!m_frozenOnDeath && !state.hitboxTrail) {
        if (!m_samples.empty()) {
            clearTrail();
        }
        return;
    }

    if (!m_frozenOnDeath && state.hitboxTrail && playLayer->m_player1) {
        recordPlayer(playLayer->m_player1);
    }

    redraw();
}

void HitboxTrail::redraw() {
    if (!m_drawNode) return;
    m_drawNode->clear();

    auto& state = ModState::get();
    bool shouldDraw = state.hitboxTrail || (m_frozenOnDeath && state.trailOnDeath);
    if (!shouldDraw || m_samples.empty()) return;

    const auto& presets = ModState::getColorPresets();
    ccColor4F trailCol = presets[std::clamp(state.trailColorIdx, 0, 7)].color4F;
    ccColor4F boxCol = presets[std::clamp(state.outsideHitboxColorIdx, 0, 7)].color4F;

    size_t count = m_samples.size();
    for (size_t i = 0; i < count; ++i) {
        float fade = static_cast<float>(i + 1) / static_cast<float>(count);
        ccColor4F segCol = { trailCol.r, trailCol.g, trailCol.b, trailCol.a * fade };

        if (i + 1 < count) {
            m_drawNode->drawSegment(m_samples[i].pos, m_samples[i + 1].pos, 1.75f, segCol);
        }

        bool isLast = (i + 1 == count);
        if (isLast || (i % 4 == 0)) {
            const auto& r = m_samples[i].box;
            ccColor4F hbCol = { boxCol.r, boxCol.g, boxCol.b, isLast ? 0.95f : (0.35f * fade) };
            CCPoint bl = ccp(r.getMinX(), r.getMinY());
            CCPoint br = ccp(r.getMaxX(), r.getMinY());
            CCPoint tr = ccp(r.getMaxX(), r.getMaxY());
            CCPoint tl = ccp(r.getMinX(), r.getMaxY());

            m_drawNode->drawSegment(bl, br, 1.f, hbCol);
            m_drawNode->drawSegment(br, tr, 1.f, hbCol);
            m_drawNode->drawSegment(tr, tl, 1.f, hbCol);
            m_drawNode->drawSegment(tl, bl, 1.f, hbCol);
        }
    }
}
