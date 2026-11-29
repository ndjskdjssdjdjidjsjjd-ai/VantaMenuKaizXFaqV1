#include "HitboxTrail.hpp"
#include "ModState.hpp"
#include <algorithm>
#include <cmath>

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

    // Ignore stationary spawn noise until player actually moves
    if (m_samples.empty()) {
        m_samples.push_back(sample);
        return;
    }

    const auto& prev = m_samples.back();
    float distSq = (sample.pos.x - prev.pos.x) * (sample.pos.x - prev.pos.x)
                 + (sample.pos.y - prev.pos.y) * (sample.pos.y - prev.pos.y);

    if (distSq < 0.04f) {
        return;
    }

    m_samples.push_back(sample);
    while (m_samples.size() > maxFrames) {
        m_samples.pop_front();
    }
}

void HitboxTrail::onPlayerDeath(PlayerObject* player) {
    auto& state = ModState::get();
    if (!state.trailOnDeath && !state.hitboxTrail) return;

    if (player && m_samples.size() >= 1) {
        TrailSample sample;
        sample.pos = player->getPosition();
        sample.box = player->getObjectRect();

        if (m_samples.empty() || !m_samples.back().pos.equals(sample.pos)) {
            m_samples.push_back(sample);
            size_t maxFrames = static_cast<size_t>(std::clamp(state.maxTrailFrames, 1, 1000));
            while (m_samples.size() > maxFrames) {
                m_samples.pop_front();
            }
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
        recordPlayer(playLayer->m_player1);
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
    if (!shouldDraw) return;

    // Do not draw a lonely single point right on spawn before movement occurs
    if (!m_frozenOnDeath && m_samples.size() < 2) return;
    if (m_frozenOnDeath && m_samples.empty()) return;

    const auto& presets = ModState::getColorPresets();
    ccColor4F trailCol = presets[std::clamp(state.trailColorIdx, 0, 7)].color;
    ccColor4F hitboxCol = presets[std::clamp(state.hitboxColorIdx, 0, 7)].color;
    ccColor4F holdBoxCol = presets[std::clamp(state.holdHitboxColorIdx, 0, 7)].color;

    ccColor4F activeBoxCol = state.holdClick ? holdBoxCol : hitboxCol;

    size_t count = m_samples.size();
    for (size_t i = 0; i < count; ++i) {
        float progress = static_cast<float>(i + 1) / static_cast<float>(count);
        // Smooth analytical alpha curve: brighter near current/death point, legible along path
        float alpha = m_frozenOnDeath
            ? (0.35f + 0.65f * progress)
            : (0.18f + 0.82f * progress * progress);

        if ((state.hitboxTrail || (m_frozenOnDeath && state.trailOnDeath)) && i + 1 < count) {
            ccColor4F segCol = { trailCol.r, trailCol.g, trailCol.b, std::min(1.0f, trailCol.a * alpha) };
            float lineThick = 1.6f + 1.4f * progress;
            m_drawNode->drawSegment(m_samples[i].pos, m_samples[i + 1].pos, lineThick, segCol);

            // Analytical frame/direction node ticks every few samples for jump arc & slope reading
            if (i % 5 == 0) {
                float dx = m_samples[i + 1].pos.x - m_samples[i].pos.x;
                float dy = m_samples[i + 1].pos.y - m_samples[i].pos.y;
                float len = std::hypot(dx, dy);
                if (len > 0.001f) {
                    float nx = -dy / len;
                    float ny = dx / len;
                    float tickHalf = 3.2f;
                    CCPoint pA = ccp(m_samples[i].pos.x - nx * tickHalf, m_samples[i].pos.y - ny * tickHalf);
                    CCPoint pB = ccp(m_samples[i].pos.x + nx * tickHalf, m_samples[i].pos.y + ny * tickHalf);
                    m_drawNode->drawSegment(pA, pB, 1.0f, { 1.f, 1.f, 1.f, alpha * 0.65f });
                }
            }
        }

        // Draw hitbox frames only when moving or frozen on death (never on initial spawn)
        bool isLast = (i + 1 == count);
        int boxInterval = count > 300 ? 10 : (count > 120 ? 5 : 3);
        bool drawBoxHere = m_frozenOnDeath
            ? (isLast || (static_cast<int>(i) % boxInterval == 0))
            : (isLast || ((static_cast<int>(i) % boxInterval == 0) && i > 0));

        if (drawBoxHere && (state.hitboxTrail || state.holdClick || (m_frozenOnDeath && state.trailOnDeath))) {
            const auto& r = m_samples[i].box;
            if (r.size.width > 0.1f && r.size.height > 0.1f) {
                float boxAlpha = isLast ? 0.95f : (0.42f * progress);
                ccColor4F hbCol = { activeBoxCol.r, activeBoxCol.g, activeBoxCol.b, boxAlpha };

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
}
