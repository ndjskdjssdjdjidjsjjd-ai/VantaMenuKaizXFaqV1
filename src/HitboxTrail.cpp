#include "ModState.hpp"
#include <Geode/modify/PlayLayer.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

class $modify(VantaHitboxTrailLayer, PlayLayer) {
    struct Fields {
        CCDrawNode* m_trailNode = nullptr;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;

        m_fields->m_trailNode = CCDrawNode::create();
        if (m_objectLayer) {
            m_objectLayer->addChild(m_fields->m_trailNode, 1500);
        }
        return true;
    }

    void drawRotatedBox(CCDrawNode* node, const CCRect& rect, float rotDeg, ccColor4F fill, float borderW, ccColor4F border) {
        float cx = rect.getMidX();
        float cy = rect.getMidY();
        float hw = rect.size.width * 0.5f;
        float hh = rect.size.height * 0.5f;

        float rad = -rotDeg * (3.14159265f / 180.f);
        float c = std::cos(rad);
        float s = std::sin(rad);

        CCPoint local[4] = { ccp(-hw, -hh), ccp(hw, -hh), ccp(hw, hh), ccp(-hw, hh) };
        CCPoint world[4];
        for (int i = 0; i < 4; ++i) {
            world[i].x = cx + (local[i].x * c - local[i].y * s);
            world[i].y = cy + (local[i].x * s + local[i].y * c);
        }
        node->drawPolygon(world, 4, fill, borderW, border);
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        auto& state = ModState::get();
        auto node = m_fields->m_trailNode;
        if (!node) return;

        node->clear();

        bool shouldRecord = state.hitboxTrail || state.trailOnDeath;
        bool shouldDraw = state.hitboxTrail || (state.trailOnDeath && state.showingDeathTrail);

        if (!shouldRecord && !shouldDraw) {
            state.player1Trail.clear();
            state.player2Trail.clear();
            return;
        }

        size_t maxFrames = static_cast<size_t>(std::clamp(state.maxTrailFrames, 1, 1000));

        auto recordPlayer = [&](PlayerObject* player, std::deque<TrailPoint>& trail) {
            if (!player || !player->isVisible()) return;
            CCRect box = player->getObjectRect();
            if (box.size.width <= 0.f || box.size.height <= 0.f) return;

            trail.push_back({ box, player->getRotation(), player->m_isSideways, 1.0f });
            while (trail.size() > maxFrames) {
                trail.pop_front();
            }
        };

        // Keep recording up to death so trailOnDeath captures the exact path into the hazard
        if (shouldRecord && !state.showingDeathTrail) {
            recordPlayer(m_player1, state.player1Trail);
            if (m_gameState.m_isDualMode) {
                recordPlayer(m_player2, state.player2Trail);
            } else {
                state.player2Trail.clear();
            }
        }

        if (!shouldDraw) return;

        ccColor4F trailCol = state.getTrailColor();
        ccColor4F outCol = state.getOutsideHitboxColor();
        ccColor4F inCol = state.getInsideHitboxColor();

        float deathScale = state.showingDeathTrail
            ? std::clamp(state.deathTrailTimer / 1.8f, 0.0f, 1.0f)
            : 1.0f;

        auto renderTrail = [&](const std::deque<TrailPoint>& trail, float hueShift) {
            size_t n = trail.size();
            for (size_t i = 0; i < n; ++i) {
                float progress = static_cast<float>(i + 1) / static_cast<float>(n);
                float alpha = progress * progress * deathScale;

                const auto& pt = trail[i];
                float r = std::clamp(trailCol.r + hueShift, 0.f, 1.f);
                float g = trailCol.g;
                float b = std::clamp(trailCol.b - hueShift, 0.f, 1.f);

                // 1. Custom Trail Segment
                drawRotatedBox(
                    node, pt.rect, pt.rotation,
                    { r, g, b, alpha * 0.24f },
                    1.1f * progress,
                    { r, g, b, alpha * 0.85f }
                );

                // 2. Custom Outside Hitbox Glow & Border
                CCRect outerRect(
                    pt.rect.origin.x - 2.5f,
                    pt.rect.origin.y - 2.5f,
                    pt.rect.size.width + 5.f,
                    pt.rect.size.height + 5.f
                );
                drawRotatedBox(
                    node, outerRect, pt.rotation,
                    { outCol.r, outCol.g, outCol.b, alpha * 0.14f },
                    0.9f * progress,
                    { outCol.r, outCol.g, outCol.b, alpha * 0.75f }
                );

                // 3. Custom Inside Hitbox Core on Recent Frames
                size_t coreWindow = std::min<size_t>(18, n);
                if (i + coreWindow >= n) {
                    CCRect innerRect(
                        pt.rect.origin.x + pt.rect.size.width * 0.25f,
                        pt.rect.origin.y + pt.rect.size.height * 0.25f,
                        pt.rect.size.width * 0.5f,
                        pt.rect.size.height * 0.5f
                    );
                    drawRotatedBox(
                        node, innerRect, pt.rotation,
                        { inCol.r, inCol.g, inCol.b, alpha * 0.38f },
                        0.8f,
                        { inCol.r, inCol.g, inCol.b, alpha * 0.92f }
                    );
                }
            }
        };

        renderTrail(state.player1Trail, 0.0f);
        renderTrail(state.player2Trail, 0.15f);
    }
};
