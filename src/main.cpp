#include "MenuOverlay.hpp"
#include "MenuBackgrounds.hpp"
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

$on_mod(Loaded) {
    listenForSettingChanges("bg-theme", [](std::shared_ptr<SettingV3>) {
        std::string value = Mod::get()->getSettingValue<std::string>("bg-theme");
        if (auto menu = CCScene::get()->getChildByType<MenuLayer>(0)) {
            if (auto oldBg = menu->getChildByID("vanta-custom-bg")) {
                oldBg->removeFromParent();
            }
            if (auto defaultBg = menu->getChildByID("main-menu-bg")) {
                defaultBg->setVisible(value == "None");
            }
            if (value != "None") {
                auto newBg = MenuBackgroundLayer::create(value);
                newBg->setID("vanta-custom-bg");
                menu->addChild(newBg, -1);
            }
        }
    });

    listenForSettingChanges("custom-bg-image", [](std::shared_ptr<SettingV3>) {
        if (Mod::get()->getSettingValue<std::string>("bg-theme") == "Custom Image") {
            if (auto menu = CCScene::get()->getChildByType<MenuLayer>(0)) {
                if (auto oldBg = menu->getChildByID("vanta-custom-bg")) {
                    oldBg->removeFromParent();
                }
                auto newBg = MenuBackgroundLayer::create("Custom Image");
                newBg->setID("vanta-custom-bg");
                menu->addChild(newBg, -1);
            }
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
