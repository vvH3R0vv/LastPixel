#pragma once
#include <SFML/Graphics.hpp>
class Player {
public:
    sf::RectangleShape shape;
    float speed = 220.f;        // top speed
    float acceleration = 1400.f; // units/sec^2 when a key is held
    float deceleration = 1800.f; // units/sec^2 when no input (friction)
    sf::Vector2f velocity{};     // current velocity, eases toward target
    int   hp = 20;
    int   maxHp = 20;
    float invTime = 0.f;
    float invDuration = 0.5f;   // length of hit invincibility (Resilience raises it)
    bool  wrap = false;         // Dimensional: leaving the box wraps to the opposite side
    bool  tookDamage = false;  // Set true on any hit; Game reads and clears each frame.
    Player();
    // Move with WASD, clamp to arena box, take wall-touch damage.
    // speedMul scales only the *target* top speed (e.g. slow zones); 1.f = normal.
    void update(float dt, sf::FloatRect box, float speedMul = 1.f);
    // Draw with invincibility flicker.
    void draw(sf::RenderWindow& win);
    // Apply damage if not currently invincible.
    void damage(int d);
    sf::FloatRect getBounds();
    sf::Vector2f  getCenter();
};