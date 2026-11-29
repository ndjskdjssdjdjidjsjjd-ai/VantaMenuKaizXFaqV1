#include "ModState.hpp"
#include "HitboxTrail.hpp"
#include "MenuBackgrounds.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GameObject.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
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

        if (state.macroPlaying && !state.macroEvents.empty()) {
            state.macroElapsed += static_cast<double>(dt);
            while (state.macroCursor < state.macroEvents.size() &&
                   state.macroEvents[state.macroCursor].time <= state.macroElapsed) {
                const auto& ev = state.macroEvents[state.macroCursor];
                int btn = 1;
                if (ev.down) {
                    this->pushButton(btn, ev.player2);
                } else {
                    this->releaseButton(btn, ev.player2);
                }
                state.macroCursor++;
            }
            if (state.macroCursor >= state.macroEvents.size()) {
                state.macroPlaying = false;
            }
        }
    }
};

class $modify(MyPlayerObject, PlayerObject) {
    bool pushButton(PlayerButton button) {
        auto& state = ModState::get();
        state.clickTimestamps.push_back(nowSeconds());

        if (state.macroRecording) {
            state.macroEvents.push_back({ state.macroElapsed, true, false });
        }

        bool res = PlayerObject::pushButton(button);
        if (state.clickHold || state.holdClick) {
            this->m_isHolding = true;
        }
        return res;
    }

    bool releaseButton(PlayerButton button) {
        auto& state = ModState::get();
        if (state.clickHold || state.holdClick) {
            return true;
        }

        if (state.macroRecording) {
            state.macroEvents.push_back({ state.macroElapsed, false, false });
        }

        return PlayerObject::releaseButton(button);
    }
};

class $modify(MyGameObject, GameObject) {
    void triggerActivated(float p0) {
        auto& state = ModState::get();
        if (state.noOrbDeath && this->m_objectType == GameObjectType::Hazard) {
            return;
        }
        GameObject::triggerActivated(p0);
    }
};
