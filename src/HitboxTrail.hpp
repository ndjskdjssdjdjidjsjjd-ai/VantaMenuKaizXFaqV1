#pragma once
#include <Geode/Geode.hpp>
#include <deque>
#include <vector>

struct TrailSample {
    cocos2d::CCPoint pos;
    cocos2d::CCRect box;
};

class HitboxTrail : public cocos2d::CCNode {
protected:
    cocos2d::CCDrawNode* m_drawNode = nullptr;
    std::deque<TrailSample> m_samples;
    bool m_frozenOnDeath = false;

    bool init() override;
    void update(float dt) override;
    void redraw();

public:
    static HitboxTrail* create();
    void recordPlayer(PlayerObject* player);
    void onPlayerDeath(PlayerObject* player);
    void clearTrail();
};
