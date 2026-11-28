#pragma once
#include <Geode/Geode.hpp>
#include <algorithm>
#include <cmath>
#include <deque>
#include <string>
#include <vector>

struct TrailPoint {
    cocos2d::CCRect rect;
    float rotation = 0.0f;
    bool isMini = false;
    float alpha = 1.0f;
};

struct ModState {
    // Gameplay & Visual Toggles
    bool noclip = false;
    bool unlockIcons = false;
    bool noOrbDeath = false;
    bool hitboxTrail = true;
    bool cheatIndicator = true;

    // Sliders / Steppers / Values
    float speed = 1.0f;
    bool fpsBypassEnabled = false;
    int targetFps = 240;
    float respawnTime = 1.0f;

    // HUD Labels Toggles
    bool showFpsLabel = true;
    bool showCpsLabel = true;
    bool showNoclipAccLabel = true;
    bool showNoclipDeathsLabel = true;

    // Live Telemetry
    float currentFps = 60.0f;
    int currentCps = 0;
    std::deque<double> clickTimestamps;

    int totalFrames = 0;
    int noclipFrames = 0;
    int noclipDeaths = 0;
    bool wasCollidingLastFrame = false;

    // Realistic Hitbox Trail Buffers
    std::deque<TrailPoint> player1Trail;
    std::deque<TrailPoint> player2Trail;

    // Menu UI State (Movable in Both Ways: Toggle Button + Main Panel)
    bool menuOpen = false;
    cocos2d::CCPoint buttonPos = { 45.0f, 250.0f };
    cocos2d::CCPoint windowPos = { 280.0f, 165.0f };

    static ModState& get() {
        static ModState instance;
        return instance;
    }

    float getNoclipAccuracy() const {
        if (totalFrames <= 0) return 100.0f;
        float cleanFrames = static_cast<float>(totalFrames - noclipFrames);
        float pct = (cleanFrames / static_cast<float>(totalFrames)) * 100.0f;
        return std::clamp(pct, 0.0f, 100.0f);
    }

    bool isCheating() const {
        return noclip || noOrbDeath || std::abs(speed - 1.0f) > 0.001f;
    }

    void resetRunStats() {
        totalFrames = 0;
        noclipFrames = 0;
        noclipDeaths = 0;
        wasCollidingLastFrame = false;
        player1Trail.clear();
        player2Trail.clear();
    }
};
