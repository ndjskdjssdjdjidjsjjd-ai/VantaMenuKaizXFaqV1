#include "ModState.hpp"
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <chrono>
#include <cmath>

using namespace geode::prelude;

class $modify(VantaPlayLayer, PlayLayer) {
    struct Fields {
        bool m_collidedThisFrame = false;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        ModState::get().resetRunStats();
        return PlayLayer::init(level, dontCreateObjects);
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

        // Trigger Hitbox Trail on Death
        if (state.trailOnDeath) {
            state.showingDeathTrail = true;
            state.deathTrailTimer = 1.6f;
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

        if (state.showingDeathTrail) {
            state.deathTrailTimer -= dt;
            if (state.deathTrailTimer <= 0.f) {
                state.showingDeathTrail = false;
                state.deathTrailTimer = 0.f;
            }
        }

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
    struct Fields {
        bool m_holdingButton = false;
        int m_lastButton = 1;
        bool m_lastIsP1 = true;
    };

    void update(float dt) {
        auto& state = ModState::get();

        // Hold Click: keeps jump/action active while enabled
        if (state.holdClick && m_player1) {
            GJBaseGameLayer::handleButton(true, m_fields->m_lastButton, m_fields->m_lastIsP1);
        }

        GJBaseGameLayer::update(dt * state.speed);
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        auto& state = ModState::get();
        m_fields->m_lastButton = button;
        m_fields->m_lastIsP1 = isPlayer1;

        if (down) {
            using namespace std::chrono;
            double now = duration<double>(steady_clock::now().time_since_epoch()).count();
            state.clickTimestamps.push_back(now);
            m_fields->m_holdingButton = true;
        } else {
            // Click Hold: holds the action down past release until a new press or toggle off
            if (state.clickHold && m_fields->m_holdingButton) {
                return;
            }
            m_fields->m_holdingButton = false;
        }

        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
};

class $modify(VantaLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        auto& state = ModState::get();

        // Copy Level support
        if (state.copyLevel && m_cloneBtn) {
            m_cloneBtn->setVisible(true);
            m_cloneBtn->setEnabled(true);
        }

        // Auto Song Download for custom songs
        if (state.autoSongDownload && level && level->m_songID > 0 && m_songWidget) {
            if (!m_songWidget->m_hasSong) {
                m_songWidget->downloadSong();
            }
        }

        return true;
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
