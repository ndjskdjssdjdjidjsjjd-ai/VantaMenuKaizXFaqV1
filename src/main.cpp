#include "MenuBackgrounds.hpp"
#include "MenuOverlay.hpp"
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <filesystem>
#include <memory>
#include <string>

using namespace geode::prelude;

static void applyMenuBackgroundSetting(const std::string& theme) {
    auto scene = CCScene::get();
    if (!scene) return;

    if (auto menu = scene->getChildByType<MenuLayer>(0)) {
        if (auto oldBg = menu->getChildByID("vanta-custom-bg")) {
            oldBg->removeFromParent();
        }
        if (auto defaultBg = menu->getChildByID("main-menu-bg")) {
            defaultBg->setVisible(theme == "None");
        }
        if (theme != "None") {
            auto newBg = MenuBackgroundLayer::create(theme);
            newBg->setID("vanta-custom-bg");
            menu->addChild(newBg, -1);
        }
    }
}

$on_mod(Loaded) {
    listenForSettingChanges("bg-theme", [](std::shared_ptr<SettingV3>) {
        std::string theme = Mod::get()->getSettingValue<std::string>("bg-theme");
        applyMenuBackgroundSetting(theme);
    });

    listenForSettingChanges("custom-bg-image", [](std::shared_ptr<SettingV3>) {
        if (Mod::get()->getSettingValue<std::string>("bg-theme") == "Custom Image") {
            applyMenuBackgroundSetting("Custom Image");
        }
    });
}

class $modify(VantaDirector, CCDirector) {
    void willSwitchToScene(CCScene* scene) {
        CCDirector::willSwitchToScene(scene);
        if (!scene) return;

        if (!scene->getChildByID("vanta-menu-overlay")) {
            auto overlay = MenuOverlay::create();
            overlay->setID("vanta-menu-overlay");
            scene->addChild(overlay, 10000);
        }
    }
};
