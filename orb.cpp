#include "orb.h"

Orb::Orb(float x, float y) {
    shape.setSize({ 12.f, 12.f });
    shape.setFillColor(sf::Color::Yellow);
    shape.setPosition({ x, y });
}

void Orb::update(float dt, sf::Vector2f /*pp*/) { life -= dt; }

void Orb::draw(sf::RenderWindow& win) { win.draw(shape); }

bool Orb::isDead() const { return life <= 0.f; }