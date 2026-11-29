#pragma once
#include <Geode/Geode.hpp>
#include <string>

class MenuBackgroundLayer : public cocos2d::CCLayer {
protected:
    cocos2d::CCDrawNode* m_skyNode = nullptr;
    cocos2d::CCDrawNode* m_detailNode = nullptr;
    std::string m_theme = "None";
    float m_time = 0.f;

    bool init(const std::string& theme);
    void update(float dt) override;

public:
    static MenuBackgroundLayer* create(const std::string& theme);
    void setTheme(const std::string& theme);
};

void applyMenuBackgroundSetting(const std::string& theme);
