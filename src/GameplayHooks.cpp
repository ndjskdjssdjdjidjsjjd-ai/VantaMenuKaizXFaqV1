#include "ModState.hpp"
#include "HitboxTrail.hpp"
#include "MenuBackgrounds.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <chrono>

using namespace geode::prelude;

namespace {
    double nowSeconds() {
        using namespace std::chrono;
        return duration<double>(steady_clock::now().time_since_epoch()).count();
    }

    void attachHitboxTrailIfMissing(PlayLayer* pl) {
        if (!pl) return;
        if (!pl->getChildByType<HitboxTrail>(0)) {
            pl->addChild(HitboxTrail::create(), 9999);
        }
    }

    bool isPlayerTwo(PlayerObject* player) {
        auto* pl = PlayLayer::get();
        return pl && player && pl->m_player2 && player == pl->m_player2;
    }
}

class $modify(MyPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;

        auto& state = ModState::get();
        state.resetAttemptStats();
        attachHitboxTrailIfMissing(this);
        if (auto* ht = this->getChildByType<HitboxTrail>(0)) {
            ht->clearTrail();
        }
        return true;
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        auto& state = ModState::get();
        state.resetAttemptStats();
        attachHitboxTrailIfMissing(this);
        if (auto* ht = this->getChildByType<HitboxTrail>(0)) {
            ht->clearTrail();
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        auto& state = ModState::get();
        attachHitboxTrailIfMissing(this);
        if (auto* ht = this->getChildByType<HitboxTrail>(0)) {
            ht->onPlayerDeath(player);
        }

        if (state.noOrbDeath && object && object->m_objectType == GameObjectType::Hazard) {
            state.recordFrame(false);
            return;
        }

        if (state.noclip) {
            state.recordFrame(true);
            return;
        }

        PlayLayer::destroyPlayer(player, object);
    }

    void update(float dt) {
        PlayLayer::update(dt);
        auto& state = ModState::get();
        attachHitboxTrailIfMissing(this);

        if (m_player1) {
            state.recordFrame(m_player1->m_isDead);
        }

        if (state.macroRecording) {
            state.macroElapsed += static_cast<double>(dt);
        }

        if (state.macroPlaying && !state.macroEvents.empty()) {
            state.macroElapsed += static_cast<double>(dt);
            while (state.macroCursor < state.macroEvents.size() &&
                   state.macroEvents[state.macroCursor].time <= state.macroElapsed) {
                const auto& ev = state.macroEvents[state.macroCursor];
                auto* targetPlayer = ev.player2 ? this->m_player2 : this->m_player1;
                if (targetPlayer) {
                    if (ev.down) {
                        targetPlayer->pushButton(PlayerButton::Jump);
                    } else if (!state.clickHold && !state.holdClick) {
                        targetPlayer->releaseButton(PlayerButton::Jump);
                    }
                }
                state.macroCursor++;
            }
            if (state.macroCursor >= state.macroEvents.size()) {
                state.macroPlaying = false;
                state.macroCursor = 0;
            }
        }
    }
};

class $modify(MyPlayerObject, PlayerObject) {
    bool pushButton(PlayerButton button) {
        auto& state = ModState::get();
        state.clickTimestamps.push_back(nowSeconds());

        if (state.macroRecording) {
            state.macroEvents.push_back({ state.macroElapsed, true, isPlayerTwo(this) });
        }

        return PlayerObject::pushButton(button);
    }

    bool releaseButton(PlayerButton button) {
        auto& state = ModState::get();
        if (state.clickHold || state.holdClick) {
            return true;
        }

        if (state.macroRecording) {
            state.macroEvents.push_back({ state.macroElapsed, false, isPlayerTwo(this) });
        }

        return PlayerObject::releaseButton(button);
    }
};
