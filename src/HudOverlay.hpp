#pragma once
#include <Geode/Geode.hpp>

class HudOverlay : public cocos2d::CCNode {
protected:
    cocos2d::CCDrawNode* m_cheatDot = nullptr;
    cocos2d::CCLabelBMFont* m_fpsLabel = nullptr;
    cocos2d::CCLabelBMFont* m_cpsLabel = nullptr;
    cocos2d::CCLabelBMFont* m_accLabel = nullptr;
    cocos2d::CCLabelBMFont* m_deathsLabel = nullptr;

    bool init() override;
    void update(float dt) override;

public:
    static HudOverlay* create();
};
