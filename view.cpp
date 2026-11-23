#include "view.h"
#include "constants.h"

sf::View makeGameView(const sf::RenderWindow& win) {
    const float ww = static_cast<float>(win.getSize().x);
    const float wh = static_cast<float>(win.getSize().y);
    const float gameAspect = static_cast<float>(LW) / static_cast<float>(LH);
    const float windowAspect = ww / wh;

    sf::View v(sf::FloatRect({ 0.f, 0.f }, { static_cast<float>(LW), static_cast<float>(LH) }));

    if (windowAspect > gameAspect) {
        // Window is wider than the game → pillarbox (black bars on sides)
        float vw = gameAspect / windowAspect;
        v.setViewport(sf::FloatRect({ (1.f - vw) * 0.5f, 0.f }, { vw, 1.f }));
    }
    else {
        // Window is taller than the game → letterbox (black bars on top/bottom)
        float vh = windowAspect / gameAspect;
        v.setViewport(sf::FloatRect({ 0.f, (1.f - vh) * 0.5f }, { 1.f, vh }));
    }

    return v;
}