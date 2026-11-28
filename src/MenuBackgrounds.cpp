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
        auto imgPath = Mod::get()->getSettingValue<std::filesystem::path>("custom-bg-image");
        if (!imgPath.empty() && std::filesystem::exists(imgPath)) {
            m_customSprite = CCSprite::create(imgPath.string().c_str());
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
    std::mt19937 rng(2209);
    std::uniform_real_distribution<float> distX(0.f, winSize.width);
    std::uniform_real_distribution<float> distY(0.f, winSize.height);
    std::uniform_real_distribution<float> dist01(0.f, 1.f);

    int count = (m_theme == "Galaxy") ? 105 : 70;

    for (int i = 0; i < count; ++i) {
        AnimatedParticle p;
        p.pos = ccp(distX(rng), distY(rng));
        p.phase = dist01(rng) * 6.2831853f;

        if (m_theme == "Summer") {
            p.vel = ccp(14.f + dist01(rng) * 20.f, 10.f + dist01(rng) * 14.f);
            p.radius = 2.5f + dist01(rng) * 4.5f;
            p.color = { 1.0f, 0.85f + dist01(rng) * 0.15f, 0.22f, 0.65f };
        } else if (m_theme == "Winter") {
            p.vel = ccp(-16.f + dist01(rng) * 32.f, -38.f - dist01(rng) * 45.f);
            p.radius = 1.8f + dist01(rng) * 3.0f;
            p.color = { 0.92f, 0.97f, 1.0f, 0.88f };
        } else if (m_theme == "Spring") {
            p.vel = ccp(22.f + dist01(rng) * 24.f, -16.f - dist01(rng) * 20.f);
            p.radius = 2.8f + dist01(rng) * 3.2f;
            p.color = { 1.0f, 0.62f + dist01(rng) * 0.24f, 0.80f, 0.85f };
        } else if (m_theme == "Fire") {
            p.vel = ccp(-14.f + dist01(rng) * 28.f, 58.f + dist01(rng) * 78.f);
            p.radius = 2.0f + dist01(rng) * 3.6f;
            p.color = { 1.0f, 0.24f + dist01(rng) * 0.52f, 0.04f, 0.88f };
        } else if (m_theme == "Galaxy") {
            p.vel = ccp(4.f + dist01(rng) * 10.f, 2.f + dist01(rng) * 6.f);
            p.radius = 1.2f + dist01(rng) * 2.6f;
            bool violet = dist01(rng) > 0.5f;
            p.color = violet
                ? ccColor4F{ 0.75f, 0.32f, 1.0f, 0.92f }
                : ccColor4F{ 0.32f, 0.88f, 1.0f, 0.92f };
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

    CCPoint fullRect[4] = {
        ccp(0.f, 0.f),
        ccp(winSize.width, 0.f),
        ccp(winSize.width, winSize.height),
        ccp(0.f, winSize.height)
    };

    if (m_theme == "Summer") {
        m_canvas->drawPolygon(fullRect, 4, { 0.12f, 0.48f, 0.82f, 0.68f }, 0.f, { 0, 0, 0, 0 });
        float pulse = 52.f + std::sin(m_time * 2.4f) * 6.f;
        m_canvas->drawDot(ccp(winSize.width - 68.f, winSize.height - 58.f), pulse, { 1.0f, 0.80f, 0.16f, 0.45f });
        m_canvas->drawDot(ccp(winSize.width - 68.f, winSize.height - 58.f), 32.f, { 1.0f, 0.95f, 0.50f, 0.92f });
    } else if (m_theme == "Winter") {
        m_canvas->drawPolygon(fullRect, 4, { 0.07f, 0.16f, 0.34f, 0.75f }, 0.f, { 0, 0, 0, 0 });
    } else if (m_theme == "Spring") {
        m_canvas->drawPolygon(fullRect, 4, { 0.15f, 0.40f, 0.28f, 0.68f }, 0.f, { 0, 0, 0, 0 });
    } else if (m_theme == "Fire") {
        m_canvas->drawPolygon(fullRect, 4, { 0.24f, 0.04f, 0.02f, 0.80f }, 0.f, { 0, 0, 0, 0 });
    } else if (m_theme == "Galaxy") {
        m_canvas->drawPolygon(fullRect, 4, { 0.04f, 0.02f, 0.12f, 0.86f }, 0.f, { 0, 0, 0, 0 });
        float nebR = 95.f + std::sin(m_time * 1.4f) * 14.f;
        m_canvas->drawDot(ccp(winSize.width * 0.32f, winSize.height * 0.62f), nebR, { 0.45f, 0.14f, 0.78f, 0.18f });
        m_canvas->drawDot(ccp(winSize.width * 0.70f, winSize.height * 0.38f), nebR * 0.85f, { 0.12f, 0.48f, 0.88f, 0.18f });
    }

    for (auto& p : m_particles) {
        p.pos.x += (p.vel.x + std::sin(m_time * 2.1f + p.phase) * 14.f) * dt;
        p.pos.y += p.vel.y * dt;

        if (p.pos.x > winSize.width + 12.f) p.pos.x = -12.f;
        if (p.pos.x < -12.f) p.pos.x = winSize.width + 12.f;
        if (p.pos.y > winSize.height + 12.f) p.pos.y = -12.f;
        if (p.pos.y < -12.f) p.pos.y = winSize.height + 12.f;

        float twinkle = (m_theme == "Galaxy")
            ? (0.5f + 0.5f * std::sin(m_time * 4.2f + p.phase))
            : 1.0f;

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
            if (auto defaultBg = this->getChildByID("main-menu-bg")) {
                defaultBg->setVisible(false);
            }
            auto customBg = MenuBackgroundLayer::create(theme);
            customBg->setID("vanta-custom-bg");
            this->addChild(customBg, -1);
        }
        return true;
    }
};
