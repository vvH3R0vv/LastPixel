#pragma once
#include <SFML/Graphics.hpp>
#include "game_object.h"

// A yellow pickup that fills 25 % of the charge bar when collected.
// Disappears on its own after 'life' seconds if not collected.
class Orb : public GameObject {
public:
    float life = 6.f;

    Orb(float x, float y);

    void update(float dt, sf::Vector2f pp = {}) override;
    void draw(sf::RenderWindow& win)         override;
    bool isDead()                      const override;
};