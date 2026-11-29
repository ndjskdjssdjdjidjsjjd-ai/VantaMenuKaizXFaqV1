#include "MenuBackgrounds.hpp"
#include <Geode/Geode.hpp>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
    constexpr int BG_TAG = 77412;

    struct ThemeStyle {
        ccColor4B tint;
        ccColor4F particleColor;
        int particleCount;
    };

    ThemeStyle styleForTheme(const std::string& theme) {
        if (theme == "Cherry Blossom") {
            return { { 255, 130, 185, 68 }, { 1.00f, 0.65f, 0.85f, 0.72f }, 22 };
        }
        if (theme == "Summer") {
            return { { 255, 195, 50, 62 }, { 1.00f, 0.85f, 0.25f, 0.68f }, 18 };
        }
        if (theme == "Winter") {
            return { { 110, 200, 255, 72 }, { 0.85f, 0.96f, 1.00f, 0.80f }, 26 };
        }
        if (theme == "Spring") {
            return { { 115, 245, 140, 62 }, { 0.55f, 1.00f, 0.65f, 0.65f }, 18 };
        }
        if (theme == "Fire") {
            return { { 255, 75, 25, 76 }, { 1.00f, 0.42f, 0.12f, 0.78f }, 24 };
        }
        if (theme == "Galaxy") {
            return { { 125, 55, 245, 78 }, { 0.72f, 0.52f, 1.00f, 0.82f }, 28 };
        }
        if (theme == "Custom Image") {
            return { { 35, 20, 65, 95 }, { 0.35f, 0.90f, 1.00f, 0.60f }, 14 };
        }
        return { { 0, 0, 0, 0 }, { 0.f, 0.f, 0.f, 0.f }, 0 };
    }

    class AnimatedThemeLayer : public CCLayer {
    private:
        struct Particle {
            float x = 0.f;
            float y = 0.f;
            float vx = 0.f;
            float vy = 0.f;
            float r = 2.f;
        };

        std::string m_theme;
        CCLayerColor* m_wash = nullptr;
        CCSprite* m_customSprite = nullptr;
        CCDrawNode* m_particlesNode = nullptr;
        std::vector<Particle> m_particles;
        float m_time = 0.f;

    public:
        static AnimatedThemeLayer* create(const std::string& theme) {
            auto ret = new AnimatedThemeLayer();
            if (ret && ret->initWithTheme(theme)) {
                ret->autorelease();
                return ret;
            }
            CC_SAFE_DELETE(ret);
            return nullptr;
        }

        bool initWithTheme(const std::string& theme) {
            if (!CCLayer::init()) return false;
            m_theme = theme;
            this->setTag(BG_TAG);

            auto win = CCDirector::sharedDirector()->getWinSize();
            auto st = styleForTheme(theme);

            if (theme == "Custom Image") {
                auto imgPath = Mod::get()->getSettingValue<std::string>("custom-bg-image");
                if (!imgPath.empty()) {
                    m_customSprite = CCSprite::create(imgPath.c_str());
                    if (m_customSprite) {
                        auto sz = m_customSprite->getContentSize();
                        if (sz.width > 1.f && sz.height > 1.f) {
                            float sx = win.width / sz.width;
                            float sy = win.height / sz.height;
                            m_customSprite->setScale(std::max(sx, sy));
                        }
                        m_customSprite->setPosition(ccp(win.width * 0.5f, win.height * 0.5f));
                        m_customSprite->setOpacity(110);
                        this->addChild(m_customSprite, 0);
                    }
                }
            }

            if (st.tint.a > 0) {
                m_wash = CCLayerColor::create(st.tint, win.width, win.height);
                this->addChild(m_wash, 1);
            }

            if (st.particleCount > 0) {
                m_particlesNode = CCDrawNode::create();
                this->addChild(m_particlesNode, 2);
                m_particles.resize(static_cast<size_t>(st.particleCount));
                for (int i = 0; i < st.particleCount; ++i) {
                    float fx = static_cast<float>((i * 73) % 100) / 100.f;
                    float fy = static_cast<float>((i * 41 + 19) % 100) / 100.f;
                    m_particles[static_cast<size_t>(i)] = {
                        fx * win.width,
                        fy * win.height,
                        ((i % 2 == 0) ? 1.f : -1.f) * (8.f + static_cast<float>(i % 14)),
                        (theme == "Fire") ? (18.f + static_cast<float>(i % 20)) : (-12.f - static_cast<float>(i % 18)),
                        1.8f + static_cast<float>(i % 3) * 0.8f
                    };
                }
            }

            this->scheduleUpdate();
            return true;
        }

        void update(float dt) override {
            m_time += dt;
            auto win = CCDirector::sharedDirector()->getWinSize();
            auto st = styleForTheme(m_theme);

            if (m_particlesNode && !m_particles.empty()) {
                m_particlesNode->clear();
                for (size_t i = 0; i < m_particles.size(); ++i) {
                    auto& p = m_particles[i];
                    p.x += (p.vx + std::sin(m_time * 1.6f + static_cast<float>(i)) * 10.f) * dt;
                    p.y += p.vy * dt;

                    if (p.y < -12.f) p.y = win.height + 12.f;
                    if (p.y > win.height + 12.f) p.y = -12.f;
                    if (p.x < -12.f) p.x = win.width + 12.f;
                    if (p.x > win.width + 12.f) p.x = -12.f;

                    m_particlesNode->drawDot(ccp(p.x, p.y), p.r, st.particleColor);
                }
            }
        }
    };

    void applyToScene(CCScene* scene, const std::string& theme) {
        if (!scene) return;
        while (auto existing = scene->getChildByTag(BG_TAG)) {
            existing->removeFromParentAndCleanup(true);
        }
        if (theme.empty() || theme == "None") return;
        scene->addChild(AnimatedThemeLayer::create(theme), 2);
    }
}

void applyMenuBackgroundSetting(const std::string& theme) {
    applyToScene(CCDirector::sharedDirector()->getRunningScene(), theme);
}

void updateMenuBackgrounds(float dt) {
    (void)dt;
    auto theme = Mod::get()->getSettingValue<std::string>("bg-theme");
    auto scene = CCDirector::sharedDirector()->getRunningScene();
    if (!scene) return;

    if (theme.empty() || theme == "None") {
        while (auto existing = scene->getChildByTag(BG_TAG)) {
            existing->removeFromParentAndCleanup(true);
        }
        return;
    }

    if (!scene->getChildByTag(BG_TAG)) {
        scene->addChild(AnimatedThemeLayer::create(theme), 2);
    }
}
