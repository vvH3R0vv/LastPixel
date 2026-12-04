#pragma once
// Minimal abstract upgrade icons, drawn from simple shapes (no image files).
// Shared by the game (cards, HUD, death screen) and the menu (leaderboards).
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include "game.h"

// ── Minimal abstract upgrade icons (drawn from simple shapes, unit box 0..1) ──
inline sf::Color iconColor(UpgradeID id) {
    switch (id) {
    case UpgradeID::HEAL_10: case UpgradeID::HP_MAX: case UpgradeID::HP_REGEN:
        return pal::c(90, 230, 120);
    case UpgradeID::SHIELD:      return pal::c(80, 200, 255);
    case UpgradeID::PHASE_SIGHT: return pal::c(255, 225, 110);
    case UpgradeID::DODGE_ROLL:  return pal::c(120, 255, 230);
    case UpgradeID::ORB_CHARGE: case UpgradeID::ORB_MAGNET: case UpgradeID::SCATTER:
        return pal::c(255, 215, 60);
    case UpgradeID::PHASE_STEP:  return pal::c(200, 80, 255);
    case UpgradeID::MOMENTUM:    return pal::c(255, 160, 40);
    case UpgradeID::LAST_STAND: case UpgradeID::SACRIFICE: case UpgradeID::PANIC:
        return pal::c(255, 90, 90);
    case UpgradeID::BULLET_TIME: return pal::c(100, 170, 255);
    case UpgradeID::SHRINK:      return pal::c(255, 120, 200);
    case UpgradeID::CLEAR:       return pal::c(255, 255, 255);
    case UpgradeID::GRAZE:       return pal::c(255, 220, 120);
    case UpgradeID::MIRROR:      return pal::c(210, 225, 255);
    case UpgradeID::POWER_DRAW:  return pal::c(255, 200, 60);
    case UpgradeID::BULWARK:     return pal::c(170, 185, 210);
    case UpgradeID::SLOW_AURA:   return pal::c(140, 200, 255);
    case UpgradeID::VANISH:      return pal::c(190, 170, 255);
    case UpgradeID::BURST:       return pal::c(255, 230, 120);
    case UpgradeID::LUCKY:       return pal::c(120, 230, 120);
    case UpgradeID::RESILIENCE:  return pal::c(150, 230, 255);
    case UpgradeID::INVISIBLE:   return pal::c(205, 205, 255);
    case UpgradeID::ADAPTIVE:    return pal::c(255, 170, 80);
    case UpgradeID::TIME_BUFFER: return pal::c(120, 190, 255);
    case UpgradeID::DIMENSIONAL: return pal::c(200, 120, 255);
    case UpgradeID::LAST_FRAME:  return pal::c(255, 140, 140);
    case UpgradeID::SCAVENGER:   return pal::c(230, 200, 90);
    case UpgradeID::GLASS:       return pal::c(190, 235, 255);
    case UpgradeID::ABSORB:      return pal::c(90, 230, 120);
    case UpgradeID::STIM:        return pal::c(255, 170, 60);
    default:                     return pal::c(200, 200, 200);
    }
}

inline void drawIcon(sf::RenderWindow& win, UpgradeID id, sf::Vector2f p, float s, sf::Color c) {
    const float th = std::max(1.f, s * 0.11f);
    auto R = [&](float x, float y, float w, float h) {          // filled rectangle
        sf::RectangleShape r(sf::Vector2f(w * s, h * s));
        r.setPosition(sf::Vector2f(p.x + x * s, p.y + y * s));
        r.setFillColor(c);
        win.draw(r);
        };
    auto O = [&](float x, float y, float w, float h) {          // outlined rectangle
        sf::RectangleShape r(sf::Vector2f(w * s, h * s));
        r.setPosition(sf::Vector2f(p.x + x * s, p.y + y * s));
        r.setFillColor(sf::Color::Transparent);
        r.setOutlineColor(c);
        r.setOutlineThickness(-th);
        win.draw(r);
        };
    auto L = [&](float x1, float y1, float x2, float y2) {      // line
        sf::Vector2f a(p.x + x1 * s, p.y + y1 * s), b(p.x + x2 * s, p.y + y2 * s);
        sf::Vector2f d = b - a;
        float len = std::sqrt(d.x * d.x + d.y * d.y);
        if (len < 0.01f) return;
        sf::RectangleShape r(sf::Vector2f(len, th));
        r.setOrigin(sf::Vector2f(0.f, th * 0.5f));
        r.setPosition(a);
        r.setRotation(sf::degrees(std::atan2(d.y, d.x) * 180.f / 3.14159265f));
        r.setFillColor(c);
        win.draw(r);
        };
    auto C = [&](float cx, float cy, float rad, bool filled) {  // circle
        sf::CircleShape k(rad * s, 20);
        k.setOrigin(sf::Vector2f(rad * s, rad * s));
        k.setPosition(sf::Vector2f(p.x + cx * s, p.y + cy * s));
        if (filled) k.setFillColor(c);
        else { k.setFillColor(sf::Color::Transparent); k.setOutlineColor(c); k.setOutlineThickness(-th); }
        win.draw(k);
        };
    auto T = [&](float x1, float y1, float x2, float y2, float x3, float y3) {   // triangle
        sf::ConvexShape t(3);
        t.setPoint(0, sf::Vector2f(p.x + x1 * s, p.y + y1 * s));
        t.setPoint(1, sf::Vector2f(p.x + x2 * s, p.y + y2 * s));
        t.setPoint(2, sf::Vector2f(p.x + x3 * s, p.y + y3 * s));
        t.setFillColor(c);
        win.draw(t);
        };

    switch (id) {
    case UpgradeID::HEAL_10:                                        // plus
        R(0.40f, 0.10f, 0.20f, 0.80f); R(0.10f, 0.40f, 0.80f, 0.20f); break;
    case UpgradeID::HP_MAX:                                         // plus in a box
        O(0.05f, 0.05f, 0.90f, 0.90f); R(0.43f, 0.25f, 0.14f, 0.50f); R(0.25f, 0.43f, 0.50f, 0.14f); break;
    case UpgradeID::SHIELD:                                         // box with a point
        O(0.15f, 0.08f, 0.70f, 0.55f); T(0.15f, 0.66f, 0.85f, 0.66f, 0.50f, 0.95f); break;
    case UpgradeID::PHASE_SIGHT:                                    // diamond eye
        L(0.05f, 0.50f, 0.50f, 0.15f); L(0.50f, 0.15f, 0.95f, 0.50f);
        L(0.95f, 0.50f, 0.50f, 0.85f); L(0.50f, 0.85f, 0.05f, 0.50f); C(0.50f, 0.50f, 0.12f, true); break;
    case UpgradeID::DODGE_ROLL:                                     // double chevron
        L(0.15f, 0.20f, 0.45f, 0.50f); L(0.45f, 0.50f, 0.15f, 0.80f);
        L(0.52f, 0.20f, 0.82f, 0.50f); L(0.82f, 0.50f, 0.52f, 0.80f); break;
    case UpgradeID::HP_REGEN:                                       // plus over dashes
        R(0.43f, 0.08f, 0.14f, 0.46f); R(0.27f, 0.24f, 0.46f, 0.14f);
        R(0.10f, 0.78f, 0.22f, 0.10f); R(0.39f, 0.78f, 0.22f, 0.10f); R(0.68f, 0.78f, 0.22f, 0.10f); break;
    case UpgradeID::ORB_CHARGE:                                     // orb with a ring
        C(0.50f, 0.50f, 0.20f, true); C(0.50f, 0.50f, 0.44f, false); break;
    case UpgradeID::PHASE_STEP:                                     // square -> ghost square
        R(0.05f, 0.35f, 0.28f, 0.30f); R(0.40f, 0.47f, 0.16f, 0.06f); O(0.64f, 0.35f, 0.30f, 0.30f); break;
    case UpgradeID::MOMENTUM:                                       // growing speed lines
        R(0.10f, 0.22f, 0.30f, 0.12f); R(0.10f, 0.44f, 0.55f, 0.12f); R(0.10f, 0.66f, 0.80f, 0.12f); break;
    case UpgradeID::LAST_STAND:                                     // box with a single core
        O(0.08f, 0.08f, 0.84f, 0.84f); R(0.40f, 0.40f, 0.20f, 0.20f); break;
    case UpgradeID::BULLET_TIME:                                    // hourglass
        T(0.20f, 0.08f, 0.80f, 0.08f, 0.50f, 0.50f); T(0.20f, 0.92f, 0.80f, 0.92f, 0.50f, 0.50f); break;
    case UpgradeID::SHRINK:                                         // big box, small core
        O(0.05f, 0.05f, 0.90f, 0.90f); R(0.38f, 0.38f, 0.24f, 0.24f); break;
    case UpgradeID::SACRIFICE:                                      // arrow into a bar
        T(0.20f, 0.15f, 0.80f, 0.15f, 0.50f, 0.62f); R(0.20f, 0.76f, 0.60f, 0.12f); break;
    case UpgradeID::CLEAR:                                          // nested squares
        O(0.05f, 0.05f, 0.90f, 0.90f); O(0.28f, 0.28f, 0.44f, 0.44f); R(0.46f, 0.46f, 0.08f, 0.08f); break;
    case UpgradeID::GRAZE:                                          // square brushing a line
        R(0.12f, 0.38f, 0.26f, 0.26f); L(0.58f, 0.08f, 0.58f, 0.92f); break;
    case UpgradeID::SCATTER:                                        // one orb split into three
        C(0.30f, 0.32f, 0.15f, true); C(0.70f, 0.32f, 0.15f, true); C(0.50f, 0.72f, 0.15f, true); break;
    case UpgradeID::ORB_MAGNET:                                     // lines pulling to an orb
        R(0.05f, 0.18f, 0.16f, 0.09f); R(0.05f, 0.455f, 0.34f, 0.09f); R(0.05f, 0.73f, 0.16f, 0.09f);
        C(0.76f, 0.50f, 0.16f, true); break;
    case UpgradeID::MIRROR:                                         // two triangles facing a line
        L(0.50f, 0.05f, 0.50f, 0.95f); T(0.08f, 0.28f, 0.40f, 0.50f, 0.08f, 0.72f);
        T(0.92f, 0.28f, 0.60f, 0.50f, 0.92f, 0.72f); break;
    case UpgradeID::PANIC:                                          // exclamation mark
        R(0.42f, 0.08f, 0.16f, 0.54f); R(0.42f, 0.72f, 0.16f, 0.16f); break;
    case UpgradeID::POWER_DRAW:                                     // stacked chevrons up
        L(0.18f, 0.48f, 0.50f, 0.16f); L(0.50f, 0.16f, 0.82f, 0.48f);
        L(0.18f, 0.84f, 0.50f, 0.52f); L(0.50f, 0.52f, 0.82f, 0.84f); break;
    case UpgradeID::BULWARK:                                        // heavy block on the ground
        R(0.20f, 0.15f, 0.60f, 0.50f); R(0.05f, 0.78f, 0.90f, 0.12f); break;
    case UpgradeID::SLOW_AURA:                                      // ring around a core
        C(0.50f, 0.50f, 0.44f, false); R(0.40f, 0.40f, 0.20f, 0.20f); break;
    case UpgradeID::VANISH:                                         // corner brackets
        R(0.08f, 0.08f, 0.30f, 0.10f); R(0.08f, 0.08f, 0.10f, 0.30f);
        R(0.62f, 0.08f, 0.30f, 0.10f); R(0.82f, 0.08f, 0.10f, 0.30f);
        R(0.08f, 0.82f, 0.30f, 0.10f); R(0.08f, 0.62f, 0.10f, 0.30f);
        R(0.62f, 0.82f, 0.30f, 0.10f); R(0.82f, 0.62f, 0.10f, 0.30f); break;
    case UpgradeID::BURST:                                          // core with four outward ticks
        R(0.40f, 0.40f, 0.20f, 0.20f); R(0.45f, 0.04f, 0.10f, 0.26f); R(0.45f, 0.70f, 0.10f, 0.26f);
        R(0.04f, 0.45f, 0.26f, 0.10f); R(0.70f, 0.45f, 0.26f, 0.10f); break;
    case UpgradeID::LUCKY:                                          // four tiles (clover)
        R(0.12f, 0.12f, 0.34f, 0.34f); R(0.54f, 0.12f, 0.34f, 0.34f);
        R(0.12f, 0.54f, 0.34f, 0.34f); R(0.54f, 0.54f, 0.34f, 0.34f); break;
    case UpgradeID::RESILIENCE:                                     // a frame and two echoes
        R(0.05f, 0.34f, 0.26f, 0.32f); O(0.37f, 0.34f, 0.26f, 0.32f); O(0.69f, 0.34f, 0.26f, 0.32f); break;
    case UpgradeID::INVISIBLE:                                      // dotted outline
        R(0.08f, 0.08f, 0.22f, 0.08f); R(0.39f, 0.08f, 0.22f, 0.08f); R(0.70f, 0.08f, 0.22f, 0.08f);
        R(0.08f, 0.84f, 0.22f, 0.08f); R(0.39f, 0.84f, 0.22f, 0.08f); R(0.70f, 0.84f, 0.22f, 0.08f);
        R(0.08f, 0.08f, 0.08f, 0.22f); R(0.08f, 0.39f, 0.08f, 0.22f); R(0.08f, 0.70f, 0.08f, 0.22f);
        R(0.84f, 0.08f, 0.08f, 0.22f); R(0.84f, 0.39f, 0.08f, 0.22f); R(0.84f, 0.70f, 0.08f, 0.22f); break;
    case UpgradeID::ADAPTIVE:                                       // tall bar, then a short one
        R(0.14f, 0.15f, 0.32f, 0.70f); R(0.56f, 0.50f, 0.30f, 0.35f); break;
    case UpgradeID::TIME_BUFFER:                                    // clock
        C(0.50f, 0.50f, 0.44f, false); L(0.50f, 0.50f, 0.50f, 0.22f); L(0.50f, 0.50f, 0.72f, 0.50f); break;
    case UpgradeID::DIMENSIONAL:                                    // two walls, an arrow through
        R(0.06f, 0.10f, 0.10f, 0.80f); R(0.84f, 0.10f, 0.10f, 0.80f);
        L(0.26f, 0.50f, 0.66f, 0.50f); T(0.62f, 0.32f, 0.62f, 0.68f, 0.80f, 0.50f); break;
    case UpgradeID::LAST_FRAME:                                     // film frames
        O(0.08f, 0.26f, 0.84f, 0.48f); L(0.36f, 0.26f, 0.36f, 0.74f); L(0.64f, 0.26f, 0.64f, 0.74f); break;
    case UpgradeID::SCAVENGER:                                      // a big orb and a small, shrunken one
        C(0.36f, 0.46f, 0.26f, true); C(0.78f, 0.74f, 0.13f, true); break;
    case UpgradeID::GLASS:                                          // a box with a crack
        O(0.14f, 0.08f, 0.72f, 0.84f); L(0.36f, 0.08f, 0.56f, 0.46f); L(0.56f, 0.46f, 0.44f, 0.92f); break;
    case UpgradeID::ABSORB:                                         // plus inside a ring: "take it in as health"
        C(0.50f, 0.50f, 0.46f, false); R(0.43f, 0.22f, 0.14f, 0.56f); R(0.22f, 0.43f, 0.56f, 0.14f); break;
    case UpgradeID::STIM:                                           // a plus over speed bars
        R(0.43f, 0.06f, 0.14f, 0.42f); R(0.29f, 0.20f, 0.42f, 0.14f);
        R(0.10f, 0.62f, 0.55f, 0.10f); R(0.30f, 0.80f, 0.60f, 0.10f); break;
    default:
        O(0.20f, 0.20f, 0.60f, 0.60f); break;
    }
}