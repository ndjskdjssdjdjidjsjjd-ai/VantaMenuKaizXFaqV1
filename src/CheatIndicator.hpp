#pragma once
#include <Geode/Geode.hpp>

class CheatIndicator : public cocos2d::CCNode {
protected:
    cocos2d::CCDrawNode* m_dotNode = nullptr;
    int m_lastState = -1;
    bool m_lastVisible = true;

    bool init() override;
    void update(float dt) override;
    void redraw(bool cheating);
    void drawCirclePoly(float radius, const cocos2d::ccColor4F& fill, const cocos2d::ccColor4F& border);

public:
    static CheatIndicator* create();
};
