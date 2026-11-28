#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "HitboxTrail.hpp"

using namespace geode::prelude;

class $modify(MyPlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);
        if (auto* scene = CCDirector::sharedDirector()->getRunningScene()) {
            if (auto* trail = scene->getChildByType<HitboxTrail>(0)) {
                trail->onPlayerDeath(player);
            }
        }
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        if (auto* scene = CCDirector::sharedDirector()->getRunningScene()) {
            if (auto* trail = scene->getChildByType<HitboxTrail>(0)) {
                trail->clearTrail();
            }
        }
    }
};
