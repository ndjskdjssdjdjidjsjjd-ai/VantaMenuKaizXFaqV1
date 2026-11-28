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

struct ColorPreset {
    const char* name;
    cocos2d::ccColor4F color;
};

struct ModState {
    // Gameplay & Visual Toggles
    bool noclip = false;
    bool unlockIcons = false;
    bool noOrbDeath = false;
    bool hitboxTrail = true;
    bool trailOnDeath = true;
    bool clickHold = false;
    bool holdClick = false;
    bool copyLevel = true;
    bool autoSongDownload = true;
    bool cheatIndicator = true;

    // Max Hitbox Trail Frames (up to 1000)
    int maxTrailFrames = 120;

    // Color Preset Indices (0..7)
    int trailColorIdx = 0;        // Red
    int outsideHitboxColorIdx = 1; // Cyan
    int insideHitboxColorIdx = 2;  // Purple

    // Sliders / Steppers / Values
    float speed = 1.0f;
    bool fpsBypassEnabled = false;
    int targetFps = 240;
    float respawnTime = 1.0f;

    // Death Trail & StartPos Switcher State
    float deathTrailTimer = 0.0f;
    bool showingDeathTrail = false;
    int activeStartPosIndex = -1;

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

    // Hitbox Trail Buffers
    std::deque<TrailPoint> player1Trail;
    std::deque<TrailPoint> player2Trail;

    // Menu UI State (Movable in Both Ways)
    bool menuOpen = false;
    cocos2d::CCPoint buttonPos = { 45.0f, 250.0f };
    cocos2d::CCPoint windowPos = { 280.0f, 165.0f };

    static ModState& get() {
        static ModState instance;
        return instance;
    }

    static const std::vector<ColorPreset>& getColorPresets() {
        static const std::vector<ColorPreset> presets = {
            { "Red",    { 1.00f, 0.18f, 0.32f, 1.00f } },
            { "Cyan",   { 0.15f, 0.88f, 1.00f, 1.00f } },
            { "Purple", { 0.72f, 0.32f, 1.00f, 1.00f } },
            { "Green",  { 0.18f, 1.00f, 0.45f, 1.00f } },
            { "Gold",   { 1.00f, 0.78f, 0.15f, 1.00f } },
            { "Orange", { 1.00f, 0.42f, 0.10f, 1.00f } },
            { "Pink",   { 1.00f, 0.35f, 0.75f, 1.00f } },
            { "White",  { 1.00f, 1.00f, 1.00f, 1.00f } }
        };
        return presets;
    }

    cocos2d::ccColor4F getTrailColor() const {
        const auto& p = getColorPresets();
        return p[std::clamp(trailColorIdx, 0, static_cast<int>(p.size()) - 1)].color;
    }

    cocos2d::ccColor4F getOutsideHitboxColor() const {
        const auto& p = getColorPresets();
        return p[std::clamp(outsideHitboxColorIdx, 0, static_cast<int>(p.size()) - 1)].color;
    }

    cocos2d::ccColor4F getInsideHitboxColor() const {
        const auto& p = getColorPresets();
        return p[std::clamp(insideHitboxColorIdx, 0, static_cast<int>(p.size()) - 1)].color;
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
        showingDeathTrail = false;
        deathTrailTimer = 0.0f;
        player1Trail.clear();
        player2Trail.clear();
    }
};
