#pragma once

#include <deque>
#include <string>
#include <vector>
#include <cocos2d.h>

struct ColorPreset {
    const char* name;
    cocos2d::ccColor4F color;
};

struct MacroEvent {
    double time = 0.0;
    bool down = true;
    bool player2 = false;
};

struct ModState {
    // Gameplay & Utility
    bool noclip = false;
    bool noOrbDeath = false;
    bool unlockIcons = false;
    bool copyLevel = false;
    bool autoSongDownload = false;
    bool cheatIndicator = true;

    // Hitbox & Clicks
    bool hitboxTrail = false;
    bool trailOnDeath = true;
    bool clickHold = false;
    bool holdClick = false;

    // Macro Bot
    bool macroRecording = false;
    bool macroPlaying = false;
    double macroElapsed = 0.0;
    size_t macroCursor = 0;
    std::vector<MacroEvent> macroEvents;

    // HUD / Graphics
    bool showFpsLabel = true;
    bool showCpsLabel = true;
    bool showNoclipAccLabel = true;
    bool showNoclipDeathsLabel = true;

    // Trail & Colors
    int maxTrailFrames = 240;
    int trailColorIdx = 1;
    int hitboxColorIdx = 0;
    int holdHitboxColorIdx = 3;

    // Physics / FPS / Respawn
    float speed = 1.0f;
    bool fpsBypassEnabled = false;
    int targetFps = 60;
    float respawnTime = 0.5f;

    // StartPos
    int activeStartPosIndex = -1;

    // UI Position & State
    bool menuOpen = false;
    cocos2d::CCPoint buttonPos = { 46.f, 220.f };
    cocos2d::CCPoint windowPos = { 0.f, 0.f };

    // Live Metrics
    float currentFps = 60.0f;
    int currentCps = 0;
    std::deque<double> clickTimestamps;

    int totalFrames = 0;
    int safeFrames = 0;
    int noclipDeaths = 0;
    bool wasDeadLastFrame = false;

    static ModState& get() {
        static ModState instance;
        return instance;
    }

    static const std::vector<ColorPreset>& getColorPresets() {
        static const std::vector<ColorPreset> presets = {
            { "Red",    { 1.00f, 0.18f, 0.24f, 1.00f } },
            { "Cyan",   { 0.18f, 0.92f, 1.00f, 1.00f } },
            { "Green",  { 0.20f, 1.00f, 0.45f, 1.00f } },
            { "Yellow", { 1.00f, 0.90f, 0.20f, 1.00f } },
            { "Purple", { 0.78f, 0.35f, 1.00f, 1.00f } },
            { "Orange", { 1.00f, 0.55f, 0.15f, 1.00f } },
            { "Pink",   { 1.00f, 0.35f, 0.75f, 1.00f } },
            { "White",  { 1.00f, 1.00f, 1.00f, 1.00f } }
        };
        return presets;
    }

    bool isCheating() const {
        return noclip;
    }

    float getNoclipAccuracy() const {
        if (totalFrames <= 0) return 100.0f;
        float pct = (static_cast<float>(safeFrames) / static_cast<float>(totalFrames)) * 100.0f;
        if (pct < 0.0f) return 0.0f;
        if (pct > 100.0f) return 100.0f;
        return pct;
    }

    void resetAttemptStats() {
        totalFrames = 0;
        safeFrames = 0;
        wasDeadLastFrame = false;
        macroElapsed = 0.0;
        macroCursor = 0;
    }

    void recordFrame(bool diedThisFrame) {
        totalFrames++;
        if (!diedThisFrame) {
            safeFrames++;
        } else if (!wasDeadLastFrame && noclip) {
            noclipDeaths++;
        }
        wasDeadLastFrame = diedThisFrame;
    }
};
