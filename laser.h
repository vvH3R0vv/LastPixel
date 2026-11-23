#pragma once
#include <SFML/Graphics.hpp>
#include "game_object.h"

class Laser : public GameObject {
public:
    bool        horizontal;
    float       firePos;
    sf::FloatRect box;
    int         dmg;
    float       startFrac;
    float       endFrac;
    bool        isSlab;

    // Rotating laser fields
    bool        isRotating = false;
    float       angle = 0.f;   // degrees, current beam angle
    float       spinSpeed = 0.f;   // degrees/sec
    sf::Vector2f pivot = {};    // pivot point for spinning beam
    float        beamHalfLen = 0.f;   // half-length of rotating beam

    bool        active = false;
    bool        done = false;
    float       telegraphTimer = 1.5f;
    float       activeTimer = 0.f;
    float       activeDuration = 0.45f; // normal lasers

    sf::RectangleShape shape;

    // Phase colour tint (the beam is drawn in shades of this)
    sf::Color tint = sf::Color(255, 255, 120);
    bool      tinted = false;
    void setTint(sf::Color c) {
        tint = c; tinted = true;
        shape.setFillColor(sf::Color(c.r, c.g, c.b, shape.getFillColor().a));
    }

    // Normal laser constructor
    Laser(bool horiz, float pos, sf::FloatRect arenaBox,
        int damage = 3,
        float sFrac = 0.f, float eFrac = 1.f,
        bool slab = false);

    // Rotating laser constructor
    static Laser makeRotating(sf::Vector2f pivotPt, float startAngle, float speed,
        float halfLen, sf::FloatRect arenaBox, int damage);

    void update(float dt, sf::Vector2f pp = {}) override;
    void draw(sf::RenderWindow& win)         override;
    bool hitsPlayer(sf::FloatRect pb)  const;
    bool isDead()                      const override;

private:
    float beamStart()  const;
    float beamLength() const;
    void  rebuildRotatingShape();
};