#pragma once
#include <SFML/Graphics.hpp>

#ifdef _WIN32
#  pragma comment(linker, "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")
#endif

// ── Logical (design) resolution ──────────────────────────────────────────────
// All game coordinates use these values.
// The window is letterboxed to maintain this ratio at any physical size.
inline constexpr int   LW = 600;
inline constexpr int   LH = 400;

// ── Difficulty scaling ────────────────────────────────────────────────────────
// Attack speed is capped at MAX_SPD.
// Beyond the cap, projectile damage starts increasing instead.
inline constexpr float MAX_SPD = 260.f;  // logical units / second

// ── Colour palette ───────────────────────────────────────────────────────────
// Only three special colours; everything else is plain white.
inline const sf::Color COL_PLAIN{ 255, 255, 255 };   // default projectiles
inline const sf::Color COL_PUSH{ 255, 190,  50 };   // pushers (amber)
inline const sf::Color COL_HOME{ 255,  70,  70 };   // homing missiles (red)
inline const sf::Color COL_LASER{ 255, 255, 120 };   // laser telegraph (yellow)

// ── Arena boundaries ─────────────────────────────────────────────────────────
inline const sf::FloatRect NORMAL_BOX{ {150.f, 100.f}, {300.f, 200.f} };
inline const sf::FloatRect SHRUNK_BOX{ {175.f, 122.f}, {250.f, 156.f} };