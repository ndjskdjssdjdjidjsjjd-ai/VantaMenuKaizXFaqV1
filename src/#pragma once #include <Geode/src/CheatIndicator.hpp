#pragma once
#include <Geode/Geode.hpp>

class CheatIndicator : public cocos2d::CCNode {
protected:
    cocos2d::CCDrawNode* m_dotNode = nullptr;
    int m_lastState = -1; // -1 = uninitialized, 0 = safe, 1 = cheating
    bool m_lastVisible = true;

    bool init() override;
    void update(float dt) override;
    void redraw(bool cheating);

public:
    static CheatIndicator* create();
};
