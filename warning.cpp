#include "warning.h"
#include <cmath>

Warning::Warning(sf::Vector2f pos, sf::Vector2f sz, sf::Color c, float dur)
    : timer(dur), maxTimer(dur), col(c)
{
    shape.setSize(sz);
    shape.setPosition(pos);
}

void Warning::update(float dt, sf::Vector2f /*pp*/) {
    timer -= dt;
}

void Warning::draw(sf::RenderWindow& win) {
    if (timer <= 0.f) return;

    float   frac = timer / maxTimer;
    float   freq = 5.f + (1.f - frac) * 16.f;

    if (static_cast<int>(timer * freq) % 2 == 0) {
        uint8_t a = static_cast<uint8_t>(80.f + frac * 175.f);
        shape.setFillColor(sf::Color(col.r, col.g, col.b, a));
        win.draw(shape);
    }
}

bool Warning::isDead() const { return timer <= 0.f; }