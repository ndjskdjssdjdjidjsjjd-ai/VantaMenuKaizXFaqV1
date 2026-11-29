#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include "MenuOverlay.hpp"
#include "MenuBackgrounds.hpp"
#include "ModState.hpp"
#include <algorithm>
#include <chrono>

using namespace geode::prelude;

namespace {
    void attachOverlayIfMissing(CCNode* parent) {
        if (!parent) return;
        if (!parent->getChildByType<MenuOverlay>(0)) {
            parent->addChild(MenuOverlay::create(), 9999);
        }
    }
}

class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        attachOverlayIfMissing(this);
        auto theme = Mod::get()->getSettingValue<std::string>("bg-theme");
        applyMenuBackgroundSetting(theme);
        return true;
    }
};

class $modify(MyPlayLayerOverlay, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        attachOverlayIfMissing(this);
        return true;
    }
};

class $modify(MyCCScheduler, CCScheduler) {
    void update(float dt) {
        auto& state = ModState::get();
        float clampedDt = std::clamp(dt, 0.0001f, 0.25f);
        float timeScale = state.speed;
        if (auto* pl = PlayLayer::get()) {
            (void)pl;
        }
        CCScheduler::update(clampedDt * timeScale);
    }
};
