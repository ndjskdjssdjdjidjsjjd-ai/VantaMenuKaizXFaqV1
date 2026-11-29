#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <cmath>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
    struct AmbientParticle {
        float nx;
        float ny;
        float size;
        float speedX;
        float speedY;
        float phase;
    };

    class RealisticBgLayer : public cocos2d::CCLayer {
    protected:
        CCDrawNode* m_skyNode = nullptr;
        CCDrawNode* m_detailNode = nullptr;
        std::vector<AmbientParticle> m_particles;
        float m_time = 0.f;
        std::string m_lastTheme;

        void initParticles() {
            m_particles.clear();
            m_particles.reserve(48);
            for (int i = 0; i < 48; ++i) {
                float a = static_cast<float>(i) * 1.6180339f;
                AmbientParticle p;
                p.nx = std::fmod(a * 0.73f, 1.0f);
                p.ny = std::fmod(a * 0.41f + 0.17f, 1.0f);
                p.size = 2.0f + static_cast<float>(i % 4) * 1.1f;
                p.speedX = -0.025f - static_cast<float>(i % 5) * 0.008f;
                p.speedY = -0.030f - static_cast<float>(i % 4) * 0.010f;
                p.phase = a * 2.5f;
                m_particles.push_back(p);
            }
        }

        void drawGradientBands(const CCSize& win, const ccColor4F& topCol, const ccColor4F& midCol, const ccColor4F& botCol) {
            constexpr int BANDS = 14;
            float bandH = win.height / static_cast<float>(BANDS);
            for (int i = 0; i < BANDS; ++i) {
                float t = static_cast<float>(i) / static_cast<float>(BANDS - 1);
                ccColor4F c;
                if (t < 0.5f) {
                    float k = t * 2.0f;
                    c = {
                        botCol.r + (midCol.r - botCol.r) * k,
                        botCol.g + (midCol.g - botCol.g) * k,
                        botCol.b + (midCol.b - botCol.b) * k,
                        0.72f
                    };
                } else {
                    float k = (t - 0.5f) * 2.0f;
                    c = {
                        midCol.r + (topCol.r - midCol.r) * k,
                        midCol.g + (topCol.g - midCol.g) * k,
                        midCol.b + (topCol.b - midCol.b) * k,
                        0.72f
                    };
                }
                float y0 = i * bandH;
                float y1 = y0 + bandH + 1.0f;
                CCPoint rect[4] = { ccp(0.f, y0), ccp(win.width, y0), ccp(win.width, y1), ccp(0.f, y1) };
                m_skyNode->drawPolygon(rect, 4, c, 0.f, { 0.f, 0.f, 0.f, 0.f });
            }
        }

        void drawPetal(CCDrawNode* node, CCPoint pos, float radius, float angle, const ccColor4F& col) {
            CCPoint pts[4];
            float cosA = std::cos(angle);
            float sinA = std::sin(angle);
            auto rot = [&](float lx, float ly) {
                return ccp(pos.x + lx * cosA - ly * sinA, pos.y + lx * sinA + ly * cosA);
            };
            pts[0] = rot(0.f, -radius);
            pts[1] = rot(radius * 0.85f, -radius * 0.1f);
            pts[2] = rot(0.f, radius);
            pts[3] = rot(-radius * 0.85f, -radius * 0.1f);
            node->drawPolygon(pts, 4, col, 0.5f, { 1.0f, 0.86f, 0.92f, col.a });
        }

    public:
        static RealisticBgLayer* create() {
            auto ret = new RealisticBgLayer();
            if (ret && ret->init()) {
                ret->autorelease();
                return ret;
            }
            CC_SAFE_DELETE(ret);
            return nullptr;
        }

        bool init() override {
            if (!CCLayer::init()) return false;
            initParticles();

            m_skyNode = CCDrawNode::create();
            m_detailNode = CCDrawNode::create();
            this->addChild(m_skyNode, 0);
            this->addChild(m_detailNode, 1);
            this->scheduleUpdate();
            return true;
        }

        void update(float dt) override {
            m_time += dt;
            auto win = CCDirector::sharedDirector()->getWinSize();
            std::string theme = Mod::get()->getSettingValue<std::string>("bg-theme");

            m_skyNode->clear();
            m_detailNode->clear();

            if (theme == "None" || theme.empty() || theme == "Custom Image") {
                this->setVisible(false);
                return;
            }
            this->setVisible(true);

            if (theme == "Cherry Blossom") {
                drawGradientBands(
                    win,
                    { 0.16f, 0.08f, 0.22f, 1.f },
                    { 0.42f, 0.18f, 0.36f, 1.f },
                    { 0.78f, 0.42f, 0.58f, 1.f }
                );
                // Soft twilight moon / sun disc
                m_detailNode->drawDot(ccp(win.width * 0.78f, win.height * 0.72f), 46.f, { 1.0f, 0.84f, 0.90f, 0.22f });
                m_detailNode->drawDot(ccp(win.width * 0.78f, win.height * 0.72f), 28.f, { 1.0f, 0.90f, 0.94f, 0.45f });

                for (auto& p : m_particles) {
                    p.nx += (p.speedX + std::sin(m_time * 1.4f + p.phase) * 0.015f) * dt;
                    p.ny += p.speedY * dt;
                    if (p.nx < -0.05f) p.nx = 1.05f;
                    if (p.ny < -0.05f) p.ny = 1.05f;

                    float sway = std::sin(m_time * 2.6f + p.phase) * 0.7f;
                    drawPetal(
                        m_detailNode,
                        ccp(p.nx * win.width, p.ny * win.height),
                        p.size * 1.4f,
                        m_time * 1.8f + p.phase + sway,
                        { 1.0f, 0.66f, 0.80f, 0.82f }
                    );
                }
            } else if (theme == "Summer") {
                drawGradientBands(
                    win,
                    { 0.08f, 0.36f, 0.72f, 1.f },
                    { 0.16f, 0.62f, 0.85f, 1.f },
                    { 0.96f, 0.76f, 0.36f, 1.f }
                );
                m_detailNode->drawDot(ccp(win.width * 0.82f, win.height * 0.76f), 58.f, { 1.0f, 0.88f, 0.40f, 0.25f });
                m_detailNode->drawDot(ccp(win.width * 0.82f, win.height * 0.76f), 34.f, { 1.0f, 0.94f, 0.65f, 0.65f });
                for (auto& p : m_particles) {
                    p.nx += p.speedX * 0.6f * dt;
                    p.ny += std::sin(m_time * 2.0f + p.phase) * 0.02f * dt;
                    if (p.nx < -0.05f) p.nx = 1.05f;
                    float pulse = 0.35f + 0.35f * std::sin(m_time * 3.5f + p.phase);
                    m_detailNode->drawDot(ccp(p.nx * win.width, p.ny * win.height), p.size * 0.75f, { 1.0f, 0.95f, 0.55f, pulse });
                }
            } else if (theme == "Winter") {
                drawGradientBands(
                    win,
                    { 0.05f, 0.12f, 0.24f, 1.f },
                    { 0.12f, 0.26f, 0.44f, 1.f },
                    { 0.32f, 0.52f, 0.68f, 1.f }
                );
                for (auto& p : m_particles) {
                    p.nx += (p.speedX * 0.5f + std::cos(m_time + p.phase) * 0.02f) * dt;
                    p.ny += p.speedY * 1.1f * dt;
                    if (p.nx < -0.05f) p.nx = 1.05f;
                    if (p.ny < -0.05f) p.ny = 1.05f;
                    m_detailNode->drawDot(ccp(p.nx * win.width, p.ny * win.height), p.size * 0.85f, { 0.92f, 0.97f, 1.0f, 0.85f });
                }
            } else if (theme == "Spring") {
                drawGradientBands(
                    win,
                    { 0.12f, 0.34f, 0.52f, 1.f },
                    { 0.22f, 0.56f, 0.42f, 1.f },
                    { 0.48f, 0.78f, 0.38f, 1.f }
                );
                for (auto& p : m_particles) {
                    p.nx += p.speedX * 0.8f * dt;
                    p.ny += (p.speedY * 0.6f + std::sin(m_time * 2.2f + p.phase) * 0.015f) * dt;
                    if (p.nx < -0.05f) p.nx = 1.05f;
                    if (p.ny < -0.05f) p.ny = 1.05f;
                    drawPetal(
                        m_detailNode,
                        ccp(p.nx * win.width, p.ny * win.height),
                        p.size * 1.2f,
                        m_time * 1.2f + p.phase,
                        { 0.55f, 0.92f, 0.45f, 0.75f }
                    );
                }
            } else if (theme == "Fire") {
                drawGradientBands(
                    win,
                    { 0.12f, 0.03f, 0.04f, 1.f },
                    { 0.45f, 0.10f, 0.04f, 1.f },
                    { 0.88f, 0.28f, 0.06f, 1.f }
                );
                for (auto& p : m_particles) {
                    p.nx += std::sin(m_time * 3.0f + p.phase) * 0.03f * dt;
                    p.ny += std::abs(p.speedY) * 1.4f * dt;
                    if (p.ny > 1.05f) {
                        p.ny = -0.03f;
                        p.nx = std::fmod(p.nx + 0.23f, 1.0f);
                    }
                    float glow = 0.4f + 0.5f * std::sin(m_time * 6.0f + p.phase);
                    m_detailNode->drawDot(ccp(p.nx * win.width, p.ny * win.height), p.size * 0.8f, { 1.0f, 0.48f, 0.10f, glow });
                }
            } else if (theme == "Galaxy") {
                drawGradientBands(
                    win,
                    { 0.04f, 0.03f, 0.12f, 1.f },
                    { 0.18f, 0.07f, 0.30f, 1.f },
                    { 0.08f, 0.18f, 0.34f, 1.f }
                );
                m_detailNode->drawDot(ccp(win.width * 0.5f, win.height * 0.55f), 95.f, { 0.55f, 0.22f, 0.88f, 0.14f });
                for (auto& p : m_particles) {
                    p.nx += p.speedX * 0.25f * dt;
                    if (p.nx < -0.05f) p.nx = 1.05f;
                    float twinkle = 0.3f + 0.7f * std::abs(std::sin(m_time * 2.5f + p.phase));
                    m_detailNode->drawDot(ccp(p.nx * win.width, p.ny * win.height), p.size * 0.65f, { 0.90f, 0.92f, 1.0f, twinkle });
                }
            }
        }
    };
}

class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto bg = RealisticBgLayer::create();
        this->addChild(bg, -1);
        return true;
    }
};
