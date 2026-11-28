#include "ModState.hpp"
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <chrono>
#include <cmath>

using namespace geode::prelude;

class $modify(VantaPlayLayer, PlayLayer) {
    struct Fields {
        bool m_collidedThisFrame = false;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        ModState::get().resetRunStats();
        return PlayLayer::init(level, useReplay, dontCreateObjects);
    }

    void resetLevel() {
        ModState::get().resetRunStats();
        PlayLayer::resetLevel();
    }

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        auto& state = ModState::get();

        // No Orb Death check (jump/dash/gravity/custom rings)
        if (state.noOrbDeath && obj != nullptr) {
            switch (obj->m_objectType) {
                case GameObjectType::YellowJumpRing:
                case GameObjectType::PinkJumpRing:
                case GameObjectType::RedJumpRing:
                case GameObjectType::GreenRing:
                case GameObjectType::DashRing:
                case GameObjectType::GravityRing:
                case GameObjectType::CustomRing:
                    return;
                default:
                    break;
            }
        }

        // Noclip + Noclip Accuracy/Deaths tracking
        if (state.noclip) {
            m_fields->m_collidedThisFrame = true;
            if (!state.wasCollidingLastFrame) {
                state.noclipDeaths++;
                state.wasCollidingLastFrame = true;
            }
            return;
        }

        PlayLayer::destroyPlayer(player, obj);

        // Custom Respawn Time override
        if (std::abs(state.respawnTime - 1.0f) > 0.01f) {
            this->stopAllActions();
            this->runAction(CCSequence::create(
                CCDelayTime::create(state.respawnTime),
                CCCallFunc::create(this, callfunc_selector(PlayLayer::resetLevel)),
                nullptr
            ));
        }
    }

    void postUpdate(float dt) {
        auto& state = ModState::get();
        state.totalFrames++;

        if (m_fields->m_collidedThisFrame) {
            state.noclipFrames++;
            m_fields->m_collidedThisFrame = false;
        } else {
            state.wasCollidingLastFrame = false;
        }

        PlayLayer::postUpdate(dt);
    }
};

class $modify(VantaBaseGameLayer, GJBaseGameLayer) {
    void update(float dt) {
        auto& state = ModState::get();
        GJBaseGameLayer::update(dt * state.speed);
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        if (down) {
            using namespace std::chrono;
            double now = duration<double>(steady_clock::now().time_since_epoch()).count();
            ModState::get().clickTimestamps.push_back(now);
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
};

class $modify(VantaGameManager, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        if (ModState::get().unlockIcons) return true;
        return GameManager::isIconUnlocked(id, type);
    }

    bool isColorUnlocked(int id, UnlockType type) {
        if (ModState::get().unlockIcons) return true;
        return GameManager::isColorUnlocked(id, type);
    }
};
