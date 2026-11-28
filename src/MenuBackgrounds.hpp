#pragma once
#include <Geode/Geode.hpp>
#include <string>
#include <vector>

struct AnimatedParticle {
    cocos2d::CCPoint pos = { 0.f, 0.f };
    cocos2d::CCPoint vel = { 0.f, 0.f };
    float radius = 2.0f;
    float phase = 0.0f;
    cocos2d::ccColor4F color = { 1.f, 1.f, 1.f, 1.f };
};

class MenuBackgroundLayer : public cocos2d::CCLayer {
protected:
    std::string m_theme;
    cocos2d::CCDrawNode* m_canvas = nullptr;
    cocos2d::CCSprite* m_customSprite = nullptr;
    std::vector<AnimatedParticle> m_particles;
    float m_time = 0.0f;

    bool init(const std::string& theme);
    void setupParticles();
    void update(float dt) override;

public:
    static MenuBackgroundLayer* create(const std::string& theme);
};
