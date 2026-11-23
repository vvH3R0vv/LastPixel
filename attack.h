#pragma once
#include <SFML/Graphics.hpp>
#include "game_object.h"

// Covers regular bullets, push-slabs, homing missiles, splitting bullets,
// and ricochet bullets.
class Attack : public GameObject {
public:
    sf::Vector2f vel;
    sf::Color    activeColor;
    float        telegraphTimer;
    float        lifetime;
    int          dmg;
    bool         isPushing = false;
    bool         isHoming = false;
    bool         active = false;

    // Acceleration: positive = speeds up, negative = slows down (px/s²)
    float        accel = 0.f;
    float        minSpeed = 0.f;
    float        maxSpeed = 9999.f;

    // ── Splitting ─────────────────────────────────────────────────────────────
    bool         isSplitter = false;   // will split mid-flight
    bool         hasSplit = false;   // already split
    float        splitTimer = 0.f;     // time until split occurs
    int          splitCount = 2;       // how many children to spawn

    // ── Ricochet ──────────────────────────────────────────────────────────────
    bool         isRicochet = false;
    int          richochetsLeft = 0;
    sf::FloatRect ricochetBox = {};      // arena bounds to bounce inside

    // Children produced by splitting (consumed by Game::update each frame)
    std::vector<Attack> spawnQueue;

    Attack(sf::Vector2f pos,
        sf::Vector2f v,
        sf::Color    col,
        sf::Vector2f sz = { 8.f, 8.f },
        bool         push = false,
        bool         homing = false,
        float        telegraph = 1.0f,
        float        life = -1.f,
        int          damage = 2,
        float        accelVal = 0.f,
        float        minSpd = 0.f,
        float        maxSpd = 9999.f);

    // pp = player centre (used only for homing steering)
    void update(float dt, sf::Vector2f pp = {}) override;
    void draw(sf::RenderWindow& win)           override;
    bool isDead()                        const override;
};