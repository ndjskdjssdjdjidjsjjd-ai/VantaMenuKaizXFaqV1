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

    CCPoint curPos = player->getPosition();
    if (!m_hasSpawnPos) {
        m_spawnPos = curPos;
        m_hasSpawnPos = true;
        return;
    }

    if (!m_hasMovedFromSpawn) {
        float dx = curPos.x - m_spawnPos.x;
        float dy = curPos.y - m_spawnPos.y;
        if ((dx * dx + dy * dy) < 6.25f) {
            return;
        }
        m_hasMovedFromSpawn = true;
        m_samples.push_back({ m_spawnPos, player->getObjectRect() });
    }

    TrailSample sample;
    sample.pos = curPos;
    sample.box = player->getObjectRect();

    if (!m_samples.empty()) {
        const auto& prev = m_samples.back();
        float distSq = (sample.pos.x - prev.pos.x) * (sample.pos.x - prev.pos.x)
                     + (sample.pos.y - prev.pos.y) * (sample.pos.y - prev.pos.y);
        if (distSq < 0.04f) {
            return;
        }
    }

    m_samples.push_back(sample);
    while (m_samples.size() > maxFrames) {
        m_samples.pop_front();
    }
}

void HitboxTrail::onPlayerDeath(PlayerObject* player) {
    auto& state = ModState::get();
    if (!state.trailOnDeath && !state.hitboxTrail) {
        clearTrail();
        return;
    }

    if (player && m_hasMovedFromSpawn) {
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

    if (m_hasMovedFromSpawn && !m_samples.empty()) {
        m_frozenOnDeath = true;
        redraw();
    } else {
        clearTrail();
    }
}

void HitboxTrail::clearTrail() {
    m_samples.clear();
    m_hasSpawnPos = false;
    m_hasMovedFromSpawn = false;
    m_frozenOnDeath = false;
    if (m_drawNode) {
        m_drawNode->clear();
    }
}

void HitboxTrail::update(float dt) {
    (void)dt;
    auto& state = ModState::get();
    auto playLayer = PlayLayer::get();

    if (!playLayer || !playLayer->m_player1) {
        if (!m_samples.empty() || m_hasSpawnPos || m_frozenOnDeath) {
            clearTrail();
        }
        return;
    }

    CCPoint p = playLayer->m_player1->getPosition();
    bool isDead = playLayer->m_player1->m_isDead;

    // Detect a fresh attempt or checkpoint respawn after death or jump-back
    if (!isDead && m_frozenOnDeath) {
        float dx = p.x - m_spawnPos.x;
        float dy = p.y - m_spawnPos.y;
        if ((dx * dx + dy * dy) > 16.0f || !state.trailOnDeath) {
            clearTrail();
        }
    } else if (!isDead && m_hasMovedFromSpawn && !m_samples.empty()) {
        float dx = p.x - m_samples.back().pos.x;
        float dy = p.y - m_samples.back().pos.y;
        if ((dx * dx + dy * dy) > 45000.f) {
            clearTrail();
        }
    }

    size_t maxFrames = static_cast<size_t>(std::clamp(state.maxTrailFrames, 1, 1000));
    while (m_samples.size() > maxFrames) {
        m_samples.pop_front();
    }

    if (m_frozenOnDeath) {
        if (state.trailOnDeath || state.hitboxTrail) {
            redraw();
        } else if (m_drawNode) {
            m_drawNode->clear();
        }
        return;
    }

    if (!state.hitboxTrail && !state.trailOnDeath) {
        if (m_drawNode) m_drawNode->clear();
        return;
    }

    if (!isDead) {
        recordPlayer(playLayer->m_player1);
    }

    if (m_hasMovedFromSpawn && state.hitboxTrail) {
        redraw();
    } else if (m_drawNode) {
        m_drawNode->clear();
    }
}

void HitboxTrail::redraw() {
    if (!m_drawNode) return;
    m_drawNode->clear();

    if (!m_hasMovedFromSpawn || m_samples.size() < 2) return;

    auto& state = ModState::get();
    bool shouldDraw = state.hitboxTrail || (m_frozenOnDeath && state.trailOnDeath);
    if (!shouldDraw) return;

    const auto& presets = ModState::getColorPresets();
    ccColor4F trailCol = presets[std::clamp(state.trailColorIdx, 0, 7)].color;
    ccColor4F hitboxCol = presets[std::clamp(state.hitboxColorIdx, 0, 7)].color;
    ccColor4F holdBoxCol = presets[std::clamp(state.holdHitboxColorIdx, 0, 7)].color;
    ccColor4F activeBoxCol = state.holdClick ? holdBoxCol : hitboxCol;

    size_t count = m_samples.size();
    for (size_t i = 0; i < count; ++i) {
        float progress = static_cast<float>(i + 1) / static_cast<float>(count);
        float alpha = m_frozenOnDeath
            ? (0.35f + 0.65f * progress)
            : (0.16f + 0.84f * progress * progress);

        if ((state.hitboxTrail || (m_frozenOnDeath && state.trailOnDeath)) && i + 1 < count) {
            ccColor4F segCol = { trailCol.r, trailCol.g, trailCol.b, std::min(1.0f, trailCol.a * alpha) };
            float lineThick = 1.5f + 1.3f * progress;
            m_drawNode->drawSegment(m_samples[i].pos, m_samples[i + 1].pos, lineThick, segCol);

            if (i % 5 == 0) {
                float dx = m_samples[i + 1].pos.x - m_samples[i].pos.x;
                float dy = m_samples[i + 1].pos.y - m_samples[i].pos.y;
                float len = std::hypot(dx, dy);
                if (len > 0.001f) {
                    float nx = -dy / len;
                    float ny = dx / len;
                    float tickHalf = 3.0f;
                    m_drawNode->drawSegment(
                        ccp(m_samples[i].pos.x - nx * tickHalf, m_samples[i].pos.y - ny * tickHalf),
                        ccp(m_samples[i].pos.x + nx * tickHalf, m_samples[i].pos.y + ny * tickHalf),
                        1.0f,
                        { 1.f, 1.f, 1.f, alpha * 0.6f }
                    );
                }
            }
        }

        bool isLast = (i + 1 == count);
        int boxInterval = count > 300 ? 10 : (count > 120 ? 5 : 3);
        bool drawBoxHere = isLast || (static_cast<int>(i) % boxInterval == 0);

        if (drawBoxHere) {
            const auto& r = m_samples[i].box;
            if (r.size.width > 0.1f && r.size.height > 0.1f) {
                float boxAlpha = isLast ? 0.95f : (0.40f * progress);
                ccColor4F hbCol = { activeBoxCol.r, activeBoxCol.g, activeBoxCol.b, boxAlpha };

                CCPoint bl = ccp(r.getMinX(), r.getMinY());
                CCPoint br = ccp(r.getMaxX(), r.getMinY());
                CCPoint tr = ccp(r.getMaxX(), r.getMaxY());
                CCPoint tl = ccp(r.getMinX(), r.getMaxY());

                float thick = isLast ? 1.7f : 1.0f;
                m_drawNode->drawSegment(bl, br, thick, hbCol);
                m_drawNode->drawSegment(br, tr, thick, hbCol);
                m_drawNode->drawSegment(tr, tl, thick, hbCol);
                m_drawNode->drawSegment(tl, bl, thick, hbCol);
            }
        }
    }
}
