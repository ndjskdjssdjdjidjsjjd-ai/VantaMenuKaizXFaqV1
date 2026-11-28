#pragma once
#include <Geode/Geode.hpp>
#include <string>
#include <vector>

class MenuOverlay : public cocos2d::CCLayer, public CCTextInputDelegate {
protected:
    cocos2d::CCNode* m_toggleBtn = nullptr;
    cocos2d::CCLayerColor* m_panel = nullptr;
    cocos2d::CCNode* m_headerBar = nullptr;

    // Live HUD Labels & Cheat Indicator Circle
    cocos2d::CCLabelBMFont* m_fpsLabel = nullptr;
    cocos2d::CCLabelBMFont* m_cpsLabel = nullptr;
    cocos2d::CCLabelBMFont* m_accLabel = nullptr;
    cocos2d::CCLabelBMFont* m_deathsLabel = nullptr;
    cocos2d::CCDrawNode* m_cheatDot = nullptr;

    // Value Labels inside Menu Panel
    cocos2d::CCLabelBMFont* m_speedValLabel = nullptr;
    cocos2d::CCLabelBMFont* m_fpsValLabel = nullptr;
    cocos2d::CCLabelBMFont* m_respawnValLabel = nullptr;
    cocos2d::CCLabelBMFont* m_trailMaxLabel = nullptr;
    cocos2d::CCLabelBMFont* m_trailColLabel = nullptr;
    cocos2d::CCLabelBMFont* m_outColLabel = nullptr;
    cocos2d::CCLabelBMFont* m_inColLabel = nullptr;
    cocos2d::CCLabelBMFont* m_spLabel = nullptr;
    cocos2d::CCLabelBMFont* m_themeValLabel = nullptr;

    // Numeric Text Inputs (Tags 1..4)
    CCTextInputNode* m_trailMaxInput = nullptr;
    CCTextInputNode* m_trailColInput = nullptr;
    CCTextInputNode* m_outColInput = nullptr;
    CCTextInputNode* m_inColInput = nullptr;

    // Dragging State for Both Ways (Button & Panel)
    enum class DragTarget { None, Button, Panel };
    DragTarget m_dragTarget = DragTarget::None;
    cocos2d::CCPoint m_touchStartPos = { 0.f, 0.f };
    cocos2d::CCPoint m_nodeStartPos = { 0.f, 0.f };
    bool m_hasMoved = false;

    bool init() override;
    void update(float dt) override;
    void buildPanel();
    void refreshLabels();
    void clampPositionsToScreen();
    void switchStartPos(int delta);

    void textChanged(CCTextInputNode* input) override;

    bool ccTouchBegan(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchMoved(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchEnded(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchCancelled(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;

public:
    static MenuOverlay* create();
    void togglePanel();
    void applyFpsSetting();
    void cycleTheme();
    void openCustomImagePicker();
};
