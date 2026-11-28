#include "MenuBackgrounds.hpp"
#include <Geode/modify/MenuLayer.hpp>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <random>

using namespace geode::prelude;

MenuBackgroundLayer* MenuBackgroundLayer::create(const std::string& theme) {
    auto ret = new MenuBackgroundLayer();
    if (ret && ret->init(theme)) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool MenuBackgroundLayer::init(const std::string& theme) {
    if (!CCLayer::init()) return false;
    m_theme = theme;

    auto winSize = CCDirector::sharedDirector()->getWinSize();

    if (m_theme == "Custom Image") {
        auto imgStr = Mod::get()->getSettingValue<std::string>("custom-bg-image");
        if (!imgStr.empty() && std::filesystem::exists(imgStr)) {
            m_customSprite = CCSprite::create(imgStr.c_str());
            if (m_customSprite && m_customSprite->getContentSize().width > 0.f && m_customSprite->getContentSize().height > 0.f) {
                float scaleX = winSize.width / m_customSprite->getContentSize().width;
                float scaleY = winSize.height / m_customSprite->getContentSize().height;
                m_customSprite->setScale(std::max(scaleX, scaleY));
                m_customSprite->setPosition(winSize * 0.5f);
                this->addChild(m_customSprite, 0);
            }
        }
    }

    m_canvas = CCDrawNode::create();
    this->addChild(m_canvas, 1);

    setupParticles();
    this->scheduleUpdate();
    return true;
}

void MenuBackgroundLayer::setupParticles() {
    m_particles.clear();
    if (m_theme == "None" || m_theme == "Custom Image") return;

    auto winSize = CCDirector::sharedDirector()->getWinSize();
    std::mt19937 rng(22091);
    std::uniform_real_distribution<float> distX(0.f, winSize.width);
    std::uniform_real_distribution<float> distY(0.f, winSize.height);
    std::uniform_real_distribution<float> dist01(0.f, 1.f);

    int count = (m_theme == "Galaxy") ? 120 : 85;

    for (int i = 0; i < count; ++i) {
        AnimatedParticle p;
        p.pos = ccp(distX(rng), distY(rng));
        p.phase = dist01(rng) * 6.2831853f;

        if (m_theme == "Summer") {
            p.vel = ccp(10.f + dist01(rng) * 16.f, 6.f + dist01(rng) * 12.f);
            p.radius = 2.0f + dist01(rng) * 3.5f;
            p.color = { 1.0f, 0.88f + dist01(rng) * 0.12f, 0.35f, 0.55f };
        } else if (m_theme == "Winter") {
            bool farLayer = i % 2 == 0;
            p.vel = ccp(-12.f + dist01(rng) * 24.f, farLayer ? (-22.f - dist01(rng) * 20.f) : (-45.f - dist01(rng) * 35.f));
            p.radius = farLayer ? (1.4f + dist01(rng) * 1.4f) : (2.6f + dist01(rng) * 2.4f);
            p.color = { 0.90f, 0.96f, 1.0f, farLayer ? 0.50f : 0.85f };
        } else if (m_theme == "Spring") {
            p.vel = ccp(18.f + dist01(rng) * 20.f, -14.f - dist01(rng) * 16.f);
            p.radius = 2.4f + dist01(rng) * 2.8f;
            p.color = (i % 3 == 0)
                ? ccColor4F{ 1.0f, 0.72f, 0.86f, 0.75f }
                : ccColor4F{ 0.75f, 1.0f, 0.82f, 0.65f };
        } else if (m_theme == "Fire") {
            p.vel = ccp(-14.f + dist01(rng) * 28.f, 48.f + dist01(rng) * 72.f);
            p.radius = 1.6f + dist01(rng) * 3.0f;
            p.color = (i % 2 == 0)
                ? ccColor4F{ 1.0f, 0.45f, 0.08f, 0.85f }
                : ccColor4F{ 1.0f, 0.78f, 0.18f, 0.75f };
        } else if (m_theme == "Galaxy") {
            p.vel = ccp(3.f + dist01(rng) * 8.f, 1.5f + dist01(rng) * 4.f);
            p.radius = 1.0f + dist01(rng) * 2.4f;
            int mode = i % 3;
            if (mode == 0) p.color = { 0.76f, 0.42f, 1.0f, 0.90f };
            else if (mode == 1) p.color = { 0.35f, 0.86f, 1.0f, 0.90f };
            else p.color = { 1.0f, 0.95f, 1.0f, 0.85f };
        }
        m_particles.push_back(p);
    }
}

void MenuBackgroundLayer::update(float dt) {
    m_time += dt;
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    if (!m_canvas) return;

    m_canvas->clear();
    if (m_theme == "None") return;

    // Subtle atmospheric tint wash so GD's menu icons/buttons stay crisp and legible
    CCPoint fullRect[4] = {
        ccp(0.f, 0.f),
        ccp(winSize.width, 0.f),
        ccp(winSize.width, winSize.height),
        ccp(0.f, winSize.height)
    };

    if (m_theme == "Summer") {
        m_canvas->drawPolygon(fullRect, 4, { 0.18f, 0.52f, 0.84f, 0.28f }, 0.f, { 0, 0, 0, 0 });
        CCPoint sunPos = ccp(winSize.width - 72.f, winSize.height - 60.f);
        float pulse = 54.f + std::sin(m_time * 2.2f) * 6.f;
        // Soft sun rays
        for (int r = 0; r < 8; ++r) {
            float angle = m_time * 0.35f + r * 0.785398f;
            CCPoint tip = ccp(sunPos.x + std::cos(angle) * (pulse + 26.f), sunPos.y + std::sin(angle) * (pulse + 26.f));
            m_canvas->drawSegment(sunPos, tip, 2.5f, { 1.0f, 0.86f, 0.32f, 0.25f });
        }
        m_canvas->drawDot(sunPos, pulse, { 1.0f, 0.82f, 0.22f, 0.30f });
        m_canvas->drawDot(sunPos, 30.f, { 1.0f, 0.96f, 0.65f, 0.82f });
    } else if (m_theme == "Winter") {
        m_canvas->drawPolygon(fullRect, 4, { 0.08f, 0.20f, 0.38f, 0.34f }, 0.f, { 0, 0, 0, 0 });
        // Gentle horizon frost wave
        CCPoint wavePts[32];
        for (int i = 0; i < 32; ++i) {
            float t = static_cast<float>(i) / 31.f;
            float x = t * winSize.width;
            float y = 26.f + std::sin(t * 6.28318f + m_time * 1.2f) * 7.f;
            wavePts[i] = ccp(x, y);
        }
        m_canvas->drawPoly(wavePts, 32, 2.0f, { 0.85f, 0.95f, 1.0f, 0.45f });
    } else if (m_theme == "Spring") {
        m_canvas->drawPolygon(fullRect, 4, { 0.18f, 0.44f, 0.32f, 0.28f }, 0.f, { 0, 0, 0, 0 });
        float bloom = 75.f + std::sin(m_time * 1.6f) * 10.f;
        m_canvas->drawDot(ccp(winSize.width * 0.22f, winSize.height * 0.72f), bloom, { 1.0f, 0.68f, 0.84f, 0.14f });
    } else if (m_theme == "Fire") {
        m_canvas->drawPolygon(fullRect, 4, { 0.28f, 0.05f, 0.02f, 0.36f }, 0.f, { 0, 0, 0, 0 });
        // Flickering lower ember glow
        float glowR = 110.f + std::sin(m_time * 5.5f) * 16.f;
        m_canvas->drawDot(ccp(winSize.width * 0.5f, 10.f), glowR, { 1.0f, 0.32f, 0.05f, 0.22f });
    } else if (m_theme == "Galaxy") {
        m_canvas->drawPolygon(fullRect, 4, { 0.05f, 0.03f, 0.14f, 0.38f }, 0.f, { 0, 0, 0, 0 });
        float nebA = 95.f + std::sin(m_time * 1.2f) * 12.f;
        float nebB = 85.f + std::cos(m_time * 1.5f) * 12.f;
        m_canvas->drawDot(ccp(winSize.width * 0.30f, winSize.height * 0.62f), nebA, { 0.52f, 0.18f, 0.88f, 0.14f });
        m_canvas->drawDot(ccp(winSize.width * 0.72f, winSize.height * 0.36f), nebB, { 0.14f, 0.56f, 0.95f, 0.14f });
    }

    for (auto& p : m_particles) {
        p.pos.x += (p.vel.x + std::sin(m_time * 2.0f + p.phase) * 14.f) * dt;
        p.pos.y += p.vel.y * dt;

        if (p.pos.x > winSize.width + 14.f) p.pos.x = -14.f;
        if (p.pos.x < -14.f) p.pos.x = winSize.width + 14.f;
        if (p.pos.y > winSize.height + 14.f) p.pos.y = -14.f;
        if (p.pos.y < -14.f) p.pos.y = winSize.height + 14.f;

        float twinkle = 1.0f;
        if (m_theme == "Galaxy") {
            twinkle = 0.45f + 0.55f * std::sin(m_time * 4.0f + p.phase);
        } else if (m_theme == "Fire") {
            twinkle = 0.55f + 0.45f * std::sin(m_time * 8.0f + p.phase);
        }

        ccColor4F c = p.color;
        c.a *= twinkle;
        m_canvas->drawDot(p.pos, p.radius, c);
    }
}

class $modify(VantaMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        std::string theme = Mod::get()->getSettingValue<std::string>("bg-theme");
        if (theme != "None") {
            auto customBg = MenuBackgroundLayer::create(theme);
            customBg->setID("vanta-custom-bg");
            // Place above base background but below main menu buttons/logo
            this->addChild(customBg, 0);
        }
        return true;
    }
};
