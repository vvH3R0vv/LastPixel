#include "laser.h"
#include <cmath>
#include <algorithm>

// Bright "firing" version of the beam tint (same lightening the old yellow used)
static sf::Color lightenTint(const sf::Color& t, int a) {
    auto up = [](uint8_t c) { return static_cast<uint8_t>(c + (255 - c) * 0.67f); };
    return sf::Color(up(t.r), up(t.g), up(t.b), static_cast<uint8_t>(a));
}

// ── Normal laser constructor ──────────────────────────────────────────────────
Laser::Laser(bool horiz, float pos, sf::FloatRect arenaBox,
    int damage, float sFrac, float eFrac, bool slab)
    : horizontal(horiz), firePos(pos), box(arenaBox),
    dmg(damage), startFrac(sFrac), endFrac(eFrac), isSlab(slab)
{
    activeDuration = 0.45f;
    if (isSlab) {
        if (horizontal) {
            float y0 = box.position.y + startFrac * box.size.y;
            float h = (endFrac - startFrac) * box.size.y;
            shape.setSize({ box.size.x, h });
            shape.setPosition({ box.position.x, y0 });
        }
        else {
            float x0 = box.position.x + startFrac * box.size.x;
            float w = (endFrac - startFrac) * box.size.x;
            shape.setSize({ w, box.size.y });
            shape.setPosition({ x0, box.position.y });
        }
        shape.setFillColor(sf::Color(tint.r, tint.g, tint.b, 30));
    }
    else {
        if (horizontal) {
            shape.setSize({ beamLength(), 16.f });
            shape.setPosition({ beamStart(), pos - 8.f });
        }
        else {
            shape.setSize({ 16.f, beamLength() });
            shape.setPosition({ pos - 8.f, beamStart() });
        }
        shape.setFillColor(sf::Color(tint.r, tint.g, tint.b, 40));
    }
}

// ── Rotating laser factory ────────────────────────────────────────────────────
Laser Laser::makeRotating(sf::Vector2f pivotPt, float startAngle, float speed,
    float halfLen, sf::FloatRect arenaBox, int damage)
{
    Laser l(true, 0.f, arenaBox, damage, 0.f, 1.f, false);
    l.isRotating = true;
    l.angle = startAngle;
    l.spinSpeed = speed;
    l.pivot = pivotPt;
    l.beamHalfLen = halfLen;
    l.activeDuration = 3.0f;   // rotating lasers last much longer
    l.telegraphTimer = 1.5f;

    // Initial shape – thin line from pivot
    l.shape.setSize({ halfLen * 2.f, 14.f });
    l.shape.setOrigin({ halfLen, 7.f });
    l.shape.setPosition(pivotPt);
    l.shape.setRotation(sf::degrees(startAngle));
    l.shape.setFillColor(sf::Color(l.tint.r, l.tint.g, l.tint.b, 40));
    return l;
}

// ── Helpers ───────────────────────────────────────────────────────────────────
float Laser::beamStart() const {
    return horizontal
        ? box.position.x + startFrac * box.size.x
        : box.position.y + startFrac * box.size.y;
}
float Laser::beamLength() const {
    return horizontal
        ? (endFrac - startFrac) * box.size.x
        : (endFrac - startFrac) * box.size.y;
}
void Laser::rebuildRotatingShape() {
    shape.setSize({ beamHalfLen * 2.f, 14.f });
    shape.setOrigin({ beamHalfLen, 7.f });
    shape.setPosition(pivot);
    shape.setRotation(sf::degrees(angle));
}

// ── Update ────────────────────────────────────────────────────────────────────
void Laser::update(float dt, sf::Vector2f /*pp*/) {
    if (isRotating) {
        if (!active) {
            telegraphTimer -= dt;
            float prog = 1.f - (telegraphTimer / 1.5f);
            uint8_t a = static_cast<uint8_t>(35.f + std::abs(std::sin(prog * 18.f)) * 80.f);
            shape.setFillColor(sf::Color(tint.r, tint.g, tint.b, a));
            rebuildRotatingShape();
            if (telegraphTimer <= 0.f) {
                active = true;
                shape.setFillColor(lightenTint(tint, 255));
            }
        }
        else {
            activeTimer += dt;
            angle += spinSpeed * dt;
            rebuildRotatingShape();
            // Fade out in the last 0.5s
            float remaining = activeDuration - activeTimer;
            uint8_t a = static_cast<uint8_t>(
                255.f * std::min(1.f, remaining / 0.5f));
            shape.setFillColor(lightenTint(tint, a));
            if (activeTimer >= activeDuration) done = true;
        }
        return;
    }

    // ── Normal laser logic ────────────────────────────────────────────────────
    if (!active) {
        telegraphTimer -= dt;

        float   prog = 1.f - (telegraphTimer / 1.5f);
        uint8_t a = static_cast<uint8_t>(
            35.f + std::abs(std::sin(prog * 18.f)) * 80.f);
        shape.setFillColor(sf::Color(tint.r, tint.g, tint.b, a));

        if (telegraphTimer <= 0.f) {
            active = true;
            if (isSlab) {
                shape.setFillColor(lightenTint(tint, 255));
            }
            else {
                if (horizontal) {
                    shape.setSize({ beamLength(), 16.f });
                    shape.setPosition({ beamStart(), firePos - 8.f });
                }
                else {
                    shape.setSize({ 16.f, beamLength() });
                    shape.setPosition({ firePos - 8.f, beamStart() });
                }
                shape.setFillColor(lightenTint(tint, 255));
            }
        }
    }
    else {
        activeTimer += dt;
        uint8_t a = static_cast<uint8_t>(
            255.f * std::max(0.f, 1.f - activeTimer / activeDuration));
        shape.setFillColor(lightenTint(tint, a));
        if (activeTimer >= activeDuration) done = true;
    }
}

// ── Hit test ──────────────────────────────────────────────────────────────────
bool Laser::hitsPlayer(sf::FloatRect pb) const {
    if (!active)
        return false;

    // Normal lasers can still use rectangle collision
    if (!isRotating)
        return shape.getGlobalBounds().findIntersection(pb).has_value();

    // ── Rotating laser precise collision ─────────────────────────────

    // Player center
    sf::Vector2f p(
        pb.position.x + pb.size.x * 0.5f,
        pb.position.y + pb.size.y * 0.5f
    );

    // Beam direction
    float rad = angle * 3.14159265f / 180.f;
    sf::Vector2f dir(std::cos(rad), std::sin(rad));

    // Beam endpoints
    sf::Vector2f a = pivot - dir * beamHalfLen;
    sf::Vector2f b = pivot + dir * beamHalfLen;

    // Closest point on segment
    sf::Vector2f ab = b - a;
    sf::Vector2f ap = p - a;

    float abLenSq = ab.x * ab.x + ab.y * ab.y;

    float t = (ap.x * ab.x + ap.y * ab.y) / abLenSq;
    t = std::clamp(t, 0.f, 1.f);

    sf::Vector2f closest = a + ab * t;

    // Distance from player center to beam
    float dx = p.x - closest.x;
    float dy = p.y - closest.y;

    float distSq = dx * dx + dy * dy;

    // Actual laser thickness
    float laserRadius = 7.f;

    return distSq <= laserRadius * laserRadius;
}
void Laser::draw(sf::RenderWindow& win) { win.draw(shape); }

bool Laser::isDead() const { return done; }