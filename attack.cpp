#include "attack.h"
#include "constants.h"
#include <cmath>
#include <algorithm>

Attack::Attack(sf::Vector2f pos, sf::Vector2f v, sf::Color col,
    sf::Vector2f sz, bool push, bool homing,
    float telegraph, float life, int damage,
    float accelVal, float minSpd, float maxSpd)
    : vel(v), activeColor(col),
    telegraphTimer(telegraph), lifetime(life), dmg(damage),
    isPushing(push), isHoming(homing),
    accel(accelVal), minSpeed(minSpd), maxSpeed(maxSpd)
{
    shape.setSize(sz);
    shape.setOrigin(sz / 2.f);
    shape.setPosition(pos);
    shape.setFillColor(sf::Color(col.r, col.g, col.b, 50));
}

void Attack::update(float dt, sf::Vector2f pp) {
    if (telegraphTimer > 0.f) {
        telegraphTimer -= dt;
        if (telegraphTimer <= 0.f) {
            active = true;
            shape.setFillColor(activeColor);
        }
        return;
    }

    // Homing
    if (isHoming) {
        sf::Vector2f d = pp - shape.getPosition();
        float        dist = std::sqrt(d.x * d.x + d.y * d.y);
        if (dist > 1.f) {
            float spd = std::sqrt(vel.x * vel.x + vel.y * vel.y);
            vel = vel * 0.96f + (d / dist) * spd * 0.04f;
            float ns = std::sqrt(vel.x * vel.x + vel.y * vel.y);
            if (ns > 0.f) vel = vel / ns * spd;
        }
    }

    // Acceleration / deceleration
    if (accel != 0.f) {
        float spd = std::sqrt(vel.x * vel.x + vel.y * vel.y);
        if (spd > 0.f) {
            float newSpd = std::clamp(spd + accel * dt, minSpeed, maxSpeed);
            vel = vel / spd * newSpd;
        }
    }

    // Move first, then bounce off walls
    shape.move(vel * dt);

    // Ricochet: bounce inside arena box AFTER moving
    if (isRicochet && richochetsLeft > 0 && active) {
        sf::Vector2f pos = shape.getPosition();
        float hw = shape.getSize().x * 0.5f;
        float hh = shape.getSize().y * 0.5f;
        bool bounced = false;

        if (pos.x - hw <= ricochetBox.position.x) {
            shape.setPosition({ ricochetBox.position.x + hw, pos.y });
            vel.x = std::abs(vel.x);
            bounced = true;
        }
        else if (pos.x + hw >= ricochetBox.position.x + ricochetBox.size.x) {
            shape.setPosition({ ricochetBox.position.x + ricochetBox.size.x - hw, pos.y });
            vel.x = -std::abs(vel.x);
            bounced = true;
        }

        pos = shape.getPosition(); // refresh after x correction
        if (pos.y - hh <= ricochetBox.position.y) {
            shape.setPosition({ pos.x, ricochetBox.position.y + hh });
            vel.y = std::abs(vel.y);
            bounced = true;
        }
        else if (pos.y + hh >= ricochetBox.position.y + ricochetBox.size.y) {
            shape.setPosition({ pos.x, ricochetBox.position.y + ricochetBox.size.y - hh });
            vel.y = -std::abs(vel.y);
            bounced = true;
        }

        if (bounced) --richochetsLeft;
    }

    // Splitting
    if (isSplitter && !hasSplit && active) {
        splitTimer -= dt;
        if (splitTimer <= 0.f) {
            hasSplit = true;
            float spd = std::sqrt(vel.x * vel.x + vel.y * vel.y);
            float baseAngle = std::atan2(vel.y, vel.x) + 3.14159f;
            float spread = 0.55f;
            float offset = -spread * (splitCount - 1) * 0.5f;
            for (int i = 0; i < splitCount; ++i) {
                float a = baseAngle + offset + i * spread;
                sf::Vector2f childVel(std::cos(a) * spd * 1.1f,
                    std::sin(a) * spd * 1.1f);
                Attack child(shape.getPosition(), childVel, activeColor,
                    shape.getSize(), false, false,
                    0.0f,
                    lifetime > 0.f ? lifetime * 0.7f : 3.5f,
                    dmg);
                child.active = true;
                child.shape.setFillColor(activeColor);
                if (isRicochet) {
                    child.isRicochet = true;
                    child.richochetsLeft = 1;
                    child.ricochetBox = ricochetBox;
                }
                spawnQueue.push_back(std::move(child));
            }
        }
    }

    // Count down lifetime; fade out visually during the last 0.8 s
    if (lifetime > 0.f) {
        lifetime -= dt;
        if (lifetime < 0.8f) {
            uint8_t a = static_cast<uint8_t>(
                255.f * std::max(0.f, lifetime / 0.8f));
            shape.setFillColor(
                sf::Color(activeColor.r, activeColor.g, activeColor.b, a));
        }
    }
}

void Attack::draw(sf::RenderWindow& win) { win.draw(shape); }

bool Attack::isDead() const {
    if (lifetime > -0.5f && lifetime <= 0.f) return true;
    // Ricochet bullets die when bounces run out then leave the arena
    if (isRicochet && richochetsLeft <= 0) {
        auto p = shape.getPosition();
        return p.x < ricochetBox.position.x
            || p.y < ricochetBox.position.y
            || p.x > ricochetBox.position.x + ricochetBox.size.x
            || p.y > ricochetBox.position.y + ricochetBox.size.y;
    }
    auto p = shape.getPosition();
    return p.x < -500.f || p.y < -500.f
        || p.x > static_cast<float>(LW) + 500.f
        || p.y > static_cast<float>(LH) + 500.f;
}