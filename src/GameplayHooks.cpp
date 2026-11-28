#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include "HitboxTrail.hpp"
#include "ModState.hpp"

using namespace geode::prelude;

namespace {
    HitboxTrail* ensureTrailNode(PlayLayer* playLayer) {
        if (!playLayer) return nullptr;
        CCNode* parent = playLayer->m_objectLayer
            ? static_cast<CCNode*>(playLayer->m_objectLayer)
            : static_cast<CCNode*>(playLayer);
        if (auto* existing = parent->getChildByType<HitboxTrail>(0)) {
            return existing;
        }
        auto* trail = HitboxTrail::create();
        parent->addChild(trail, 999);
        return trail;
    }
}

class $modify(MyGameManager, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        if (ModState::get().unlockIcons) {
            return true;
        }
        return GameManager::isIconUnlocked(id, type);
    }

    bool isColorUnlocked(int id, UnlockType type) {
        if (ModState::get().unlockIcons) {
            return true;
        }
        return GameManager::isColorUnlocked(id, type);
    }
};

class $modify(MyPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        ensureTrailNode(this);
        ModState::get().noclipFrames = 0;
        ModState::get().noclipSafeFrames = 0;
        ModState::get().noclipDeaths = 0;
        return true;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        auto& state = ModState::get();

        if (auto* trail = ensureTrailNode(this)) {
            trail->onPlayerDeath(player);
        }

        if (state.noclip) {
            state.noclipDeaths++;
            state.noclipFrames++;
            return;
        }

        PlayLayer::destroyPlayer(player, object);
    }

    void update(float dt) {
        PlayLayer::update(dt);
        auto& state = ModState::get();
        if (state.noclip && !m_isDead) {
            state.noclipFrames++;
            state.noclipSafeFrames++;
        }
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        auto& state = ModState::get();
        state.noclipFrames = 0;
        state.noclipSafeFrames = 0;
        if (auto* trail = ensureTrailNode(this)) {
            trail->clearTrail();
        }
    }
};
