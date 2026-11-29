#pragma once

#include <deque>
#include <cocos2d.h>
#include <Geode/Geode.hpp>

struct TrailSample {
    cocos2d::CCPoint pos;
    cocos2d::CCRect box;
};

class HitboxTrail : public cocos2d::CCNode {
protected:
    cocos2d::CCDrawNode* m_drawNode = nullptr;
    std::deque<TrailSample> m_samples;
    cocos2d::CCPoint m_spawnPos = { 0.f, 0.f };
    bool m_hasSpawnPos = false;
    bool m_hasMovedFromSpawn = false;
    bool m_frozenOnDeath = false;

public:
    static HitboxTrail* create();
    bool init() override;
    void update(float dt) override;

    void recordPlayer(PlayerObject* player);
    void onPlayerDeath(PlayerObject* player);
    void clearTrail();
    void redraw();
};
