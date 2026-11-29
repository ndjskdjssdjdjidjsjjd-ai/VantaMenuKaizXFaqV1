if (m_cheatDot) {
    m_cheatDot->setVisible(state.cheatIndicator);
    if (state.cheatIndicator) {
        m_cheatDot->clear();
        bool cheating = state.isCheating();
        ccColor4F fillColor = cheating
            ? ccColor4F{ 1.00f, 0.16f, 0.20f, 1.00f }
            : ccColor4F{ 0.16f, 1.00f, 0.38f, 1.00f };
        ccColor4F borderColor = cheating
            ? ccColor4F{ 1.00f, 0.65f, 0.68f, 1.00f }
            : ccColor4F{ 0.68f, 1.00f, 0.78f, 1.00f };

        constexpr int SEGMENTS = 32;
        constexpr float RADIUS = 6.0f;
        CCPoint verts[SEGMENTS];
        for (int i = 0; i < SEGMENTS; ++i) {
            float angle = (2.0f * static_cast<float>(M_PI) * static_cast<float>(i)) / static_cast<float>(SEGMENTS);
            verts[i] = ccp(std::cos(angle) * RADIUS, std::sin(angle) * RADIUS);
        }
        m_cheatDot->drawPolygon(verts, SEGMENTS, fillColor, 1.25f, borderColor);
    }
}
