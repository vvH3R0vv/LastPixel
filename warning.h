#pragma once
#include <SFML/Graphics.hpp>
#include "game_object.h"

// A blinking coloured rectangle drawn just outside the arena border.
// It blinks faster as it expires, cueing the player how much time they have.
struct Warning : public GameObject {
    float     timer;
    float     maxTimer;
    sf::Color col;

    Warning(sf::Vector2f pos, sf::Vector2f sz, sf::Color c, float dur);

    void update(float dt, sf::Vector2f pp = {}) override;
    void draw(sf::RenderWindow& win)         override;
    bool isDead()                      const override;
};