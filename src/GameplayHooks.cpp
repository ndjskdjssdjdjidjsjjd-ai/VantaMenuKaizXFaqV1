#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "HitboxTrail.hpp"

using namespace geode::prelude;

namespace {
    HitboxTrail* ensureTrailNode(PlayLayer* playLayer) {
        if (!playLayer) return nullptr;
        CCNode* parent = playLayer->m_objectLayer ? static_cast<CCNode*>(playLayer->m_objectLayer) : static_cast<CCNode*>(playLayer);
        if (auto* existing = parent->getChildByType<HitboxTrail>(0)) {
            return existing;
        }
        auto* trail = HitboxTrail::create();
        parent->addChild(trail, 999);
        return trail;
    }
}

class $modify(MyPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        ensureTrailNode(this);
        return true;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (auto* trail = ensureTrailNode(this)) {
            trail->onPlayerDeath(player);
        }
        PlayLayer::destroyPlayer(player, object);
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        if (auto* trail = ensureTrailNode(this)) {
            trail->clearTrail();
        }
    }
};
