#pragma once
#include <Geode/Geode.hpp>
#include <deque>
#include <string>
#include <vector>

struct ColorPreset {
    const char* name;
    cocos2d::ccColor4F color;
};

struct ModState {
    bool menuOpen = false;
    cocos2d::CCPoint buttonPos = { 0.f, 0.f };
    cocos2d::CCPoint windowPos = { 0.f, 0.f };

    // Main gameplay toggles
    bool noclip = false;
    bool noOrbDeath = false;
    bool unlockIcons = false;
    bool copyLevel = false;
    bool autoSongDownload = false;
    bool cheatIndicator = true;

    // Hitbox & hold hitbox toggles
    bool hitboxTrail = false;
    bool trailOnDeath = true;
    bool clickHold = false;
    bool holdClick = false;

    // Graphics & HUD toggles
    bool showFpsLabel = true;
    bool showCpsLabel = true;
    bool showNoclipAccLabel = false;
    bool showNoclipDeathsLabel = false;

    // Values
    float speed = 1.0f;
    bool fpsBypassEnabled = false;
    int targetFps = 240;
    float respawnTime = 1.0f;
    int maxTrailFrames = 120;

    // Custom color preset indices (0..7 => displayed as 1..8)
    int hitboxColorIdx = 0;      // Hitbox color
    int holdHitboxColorIdx = 1;  // Hold hitbox color
    int trailColorIdx = 2;       // Trail color
    int activeStartPosIndex = -1;

    // Live metrics
    float currentFps = 60.f;
    int currentCps = 0;
    std::deque<double> clickTimestamps;
    int noclipFrames = 0;
    int noclipSafeFrames = 0;
    int noclipDeaths = 0;

    static ModState& get() {
        static ModState instance;
        return instance;
    }

    static const std::vector<ColorPreset>& getColorPresets() {
        static const std::vector<ColorPreset> presets = {
            { "Red",    { 1.00f, 0.18f, 0.25f, 1.00f } },
            { "Cyan",   { 0.15f, 0.90f, 1.00f, 1.00f } },
            { "Purple", { 0.72f, 0.30f, 1.00f, 1.00f } },
            { "Green",  { 0.20f, 1.00f, 0.40f, 1.00f } },
            { "Yellow", { 1.00f, 0.90f, 0.20f, 1.00f } },
            { "Orange", { 1.00f, 0.55f, 0.15f, 1.00f } },
            { "Pink",   { 1.00f, 0.35f, 0.75f, 1.00f } },
            { "White",  { 1.00f, 1.00f, 1.00f, 1.00f } },
        };
        return presets;
    }

    bool isCheating() const {
        return noclip || noOrbDeath || clickHold || holdClick || (std::abs(speed - 1.0f) > 0.01f);
    }

    float getNoclipAccuracy() const {
        if (noclipFrames <= 0) return 100.0f;
        return (static_cast<float>(noclipSafeFrames) / static_cast<float>(noclipFrames)) * 100.0f;
    }
};
