#pragma once
#include <SFML/Graphics.hpp>

// ── Abstract base for every drawable, updatable game entity ──────────────────
// Attack, Orb, Warning, and Laser all share this interface.
// Game loops can treat them uniformly where needed.
class GameObject {
public:
    sf::RectangleShape shape;

    // dt      – seconds since last frame
    // pp      – player centre (used by homing attacks; ignored by others)
    virtual void update(float dt, sf::Vector2f pp = {}) = 0;
    virtual void draw(sf::RenderWindow& win) = 0;

    // True when the object should be removed from the world.
    virtual bool isDead() const = 0;

    virtual ~GameObject() = default;
};