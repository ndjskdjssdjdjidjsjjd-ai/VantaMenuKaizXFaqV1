#include "MenuBackgrounds.hpp"
#include <Geode/Geode.hpp>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
    constexpr int BG_TAG = 77412;

    enum class ThemeKind {
        None,
        CherryBlossom,
        Summer,
        Winter,
        SpringNoBirds,
        Fire,
        Galaxy,
        CustomImage
    };

    struct ThemeStyle {
        ThemeKind kind = ThemeKind::None;
        ccColor4B tint;
        ccColor4F particleColor;
        ccColor4F accentColor;
        int particleCount;
    };

    ThemeKind kindFromName(const std::string& theme) {
        if (theme == "Cherry Blossom") return ThemeKind::CherryBlossom;
        if (theme == "Summer") return ThemeKind::Summer;
        if (theme == "Winter") return ThemeKind::Winter;
        if (theme == "Spring" || theme == "Spring (No Birds)") return ThemeKind::SpringNoBirds;
        if (theme == "Fire") return ThemeKind::Fire;
        if (theme == "Galaxy") return ThemeKind::Galaxy;
        if (theme == "Custom Image") return ThemeKind::CustomImage;
        return ThemeKind::None;
    }

    ThemeStyle styleForTheme(const std::string& theme) {
        switch (kindFromName(theme)) {
            case ThemeKind::CherryBlossom:
                return { ThemeKind::CherryBlossom, { 255, 130, 185, 68 }, { 1.00f, 0.65f, 0.85f, 0.78f }, { 1.00f, 0.85f, 0.94f, 0.55f }, 24 };
            case ThemeKind::Summer:
                return { ThemeKind::Summer, { 255, 185, 35, 64 }, { 1.00f, 0.90f, 0.30f, 0.82f }, { 1.00f, 0.62f, 0.15f, 0.45f }, 20 };
            case ThemeKind::Winter:
                return { ThemeKind::Winter, { 95, 195, 255, 74 }, { 0.88f, 0.97f, 1.00f, 0.85f }, { 0.55f, 0.82f, 1.00f, 0.50f }, 30 };
            case ThemeKind::SpringNoBirds:
                return { ThemeKind::SpringNoBirds, { 95, 235, 130, 62 }, { 0.62f, 1.00f, 0.70f, 0.75f }, { 0.95f, 1.00f, 0.72f, 0.55f }, 22 };
            case ThemeKind::Fire:
                return { ThemeKind::Fire, { 245, 65, 20, 78 }, { 1.00f, 0.45f, 0.10f, 0.88f }, { 1.00f, 0.85f, 0.25f, 0.75f }, 28 };
            case ThemeKind::Galaxy:
                return { ThemeKind::Galaxy, { 95, 40, 220, 84 }, { 0.82f, 0.68f, 1.00f, 0.90f }, { 0.35f, 0.85f, 1.00f, 0.65f }, 34 };
            case ThemeKind::CustomImage:
                return { ThemeKind::CustomImage, { 35, 20, 65, 95 }, { 0.35f, 0.90f, 1.00f, 0.65f }, { 0.75f, 0.45f, 1.00f, 0.50f }, 16 };
            case ThemeKind::None:
            default:
                return { ThemeKind::None, { 0, 0, 0, 0 }, { 0.f, 0.f, 0.f, 0.f }, { 0.f, 0.f, 0.f, 0.f }, 0 };
        }
    }

    class AnimatedThemeLayer : public CCLayer {
    private:
        struct Particle {
            float x = 0.f;
            float y = 0.f;
            float vx = 0.f;
            float vy = 0.f;
            float r = 2.f;
            float phase = 0.f;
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

            if (st.kind == ThemeKind::CustomImage) {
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
                    float vx = 0.f;
                    float vy = 0.f;
                    float r = 1.8f + static_cast<float>(i % 3) * 0.8f;

                    switch (st.kind) {
                        case ThemeKind::Fire:
                            vx = ((i % 2 == 0) ? 1.f : -1.f) * (6.f + static_cast<float>(i % 10));
                            vy = 24.f + static_cast<float>(i % 28);
                            r = 1.6f + static_cast<float>(i % 3) * 0.7f;
                            break;
                        case ThemeKind::Winter:
                            vx = ((i % 2 == 0) ? 1.f : -1.f) * (5.f + static_cast<float>(i % 8));
                            vy = -18.f - static_cast<float>(i % 16);
                            r = 1.8f + static_cast<float>(i % 3) * 0.7f;
                            break;
                        case ThemeKind::Summer:
                            vx = ((i % 2 == 0) ? 1.f : -1.f) * (5.f + static_cast<float>(i % 9));
                            vy = 4.f + static_cast<float>(i % 7);
                            r = 2.2f + static_cast<float>(i % 3) * 0.9f;
                            break;
                        case ThemeKind::Galaxy:
                            vx = ((i % 2 == 0) ? 1.f : -1.f) * (2.f + static_cast<float>(i % 5));
                            vy = ((i % 3 == 0) ? 1.f : -1.f) * (2.f + static_cast<float>(i % 5));
                            r = 1.2f + static_cast<float>(i % 4) * 0.65f;
                            break;
                        case ThemeKind::SpringNoBirds:
                        case ThemeKind::CherryBlossom:
                        default:
                            vx = ((i % 2 == 0) ? 1.f : -1.f) * (8.f + static_cast<float>(i % 13));
                            vy = -11.f - static_cast<float>(i % 14);
                            r = 1.9f + static_cast<float>(i % 3) * 0.75f;
                            break;
                    }

                    m_particles[static_cast<size_t>(i)] = {
                        fx * win.width,
                        fy * win.height,
                        vx,
                        vy,
                        r,
                        static_cast<float>(i) * 0.65f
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

            if (m_wash && st.tint.a > 0) {
                float pulse = 0.88f + 0.12f * std::sin(m_time * 1.5f);
                GLubyte alpha = static_cast<GLubyte>(std::clamp(static_cast<float>(st.tint.a) * pulse, 10.f, 140.f));
                m_wash->setOpacity(alpha);
            }

            if (m_particlesNode && !m_particles.empty()) {
                m_particlesNode->clear();

                if (st.kind == ThemeKind::Summer) {
                    float glowRadius = 28.f + 4.f * std::sin(m_time * 1.8f);
                    m_particlesNode->drawDot(ccp(win.width * 0.85f, win.height * 0.82f), glowRadius, st.accentColor);
                }

                for (size_t i = 0; i < m_particles.size(); ++i) {
                    auto& p = m_particles[i];
                    float sway = (st.kind == ThemeKind::Galaxy)
                        ? std::cos(m_time * 0.8f + p.phase) * 3.f
                        : std::sin(m_time * 1.7f + p.phase) * 11.f;

                    p.x += (p.vx + sway) * dt;
                    p.y += p.vy * dt;

                    if (p.y < -14.f) p.y = win.height + 14.f;
                    if (p.y > win.height + 14.f) p.y = -14.f;
                    if (p.x < -14.f) p.x = win.width + 14.f;
                    if (p.x > win.width + 14.f) p.x = -14.f;

                    ccColor4F col = st.particleColor;
                    float radius = p.r;

                    if (st.kind == ThemeKind::Galaxy) {
                        float twinkle = 0.45f + 0.55f * std::sin(m_time * 3.0f + p.phase);
                        col.a = std::clamp(st.particleColor.a * twinkle, 0.1f, 1.0f);
                        if (i % 4 == 0) {
                            col = st.accentColor;
                            col.a = std::clamp(st.accentColor.a * twinkle, 0.1f, 1.0f);
                        }
                    } else if (st.kind == ThemeKind::Fire) {
                        float flicker = 0.65f + 0.35f * std::sin(m_time * 6.5f + p.phase);
                        col = (i % 3 == 0) ? st.accentColor : st.particleColor;
                        col.a = std::clamp(col.a * flicker, 0.15f, 1.0f);
                        radius = p.r * (0.8f + 0.3f * flicker);
                    }

                    m_particlesNode->drawDot(ccp(p.x, p.y), radius, col);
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
