#pragma once
// ── Attack-pattern parameters ────────────────────────────────────────────────────────────
// Every number that shapes a pattern (sizes, speeds, counts, timings, margins) lives here,
// grouped by pattern. Speeds are multipliers of the current difficulty speed ("spd").
#include "style.h"

inline constexpr float DEG2RAD = 3.14159265f / 180.f;

// ── Shared ────────────────────────────────────────────────────────────────────────────────
inline constexpr float WARN_BAR_THICKNESS = 8.f;    // edge warning markers: thickness...
inline constexpr float WARN_BAR_GAP = 4.f;          // ...and distance from the arena edge
inline constexpr float WARNING_TIME = 1.5f;         // standard warning before lasers, mines and zones
inline constexpr float PATTERN_TELEGRAPH = 1.0f;    // default warning before bullet patterns (s)
inline constexpr float VOID_TELEGRAPH = 0.1f;       // VOID: almost no warning
inline constexpr float ECHO_TELEGRAPH = 0.7f;       // ECHO: short warning
inline constexpr float WARN_SPAN_WIDE = 0.9f;       // a warning covers this fraction of the arena side
inline constexpr float SPAWN_MARGIN = 20.f;         // random spawns stay this far from the arena edge
inline const sf::Vector2f BULLET_SMALL{ 8.f, 8.f };
inline const sf::Vector2f BULLET_MEDIUM{ 10.f, 10.f };
inline const sf::Vector2f BULLET_LARGE{ 12.f, 12.f };
inline const sf::Vector2f ARENA_CENTRE{ 300.f, 200.f };   // centre of the normal arena in game coordinates

// aimed shots
inline constexpr int   AIM_MISS_PERCENT = 35;       // chance an aimed shot misses a little
inline constexpr float AIM_MISS_MIN_RAD = 0.08f;    // ...by 5-10 degrees
inline constexpr float AIM_MISS_STEP_RAD = 0.012f;
inline constexpr float AIM_BLIND_MIN_RAD = 0.35f;   // while invisible / vanished: 20-40 degrees
inline constexpr float AIM_BLIND_STEP_RAD = 0.01f;

// ── Lasers ────────────────────────────────────────────────────────────────────────────────
inline constexpr float AIMED_LASER_TELEGRAPH = 1.1f;
inline constexpr float AIMED_LASER_BLIND_OFFSET = 70.f;   // wrong-row offset while you are hidden (+ up to 70 more)
inline constexpr int   AIMED_LASER_BLIND_VAR = 70;
inline constexpr int   AIMED_LASER_BOTH_ONE_IN = 3;       // 1 in 3 aimed lasers also fires the other axis
inline constexpr int   LASER_SERIES_LANES = 4;            // strips in a laser series (one is safe)
inline constexpr float ROT_LASER_REACH = 0.65f;           // rotating laser half-length, x the arena's longer side
inline constexpr float ROT_SPIN_BASE = 55.f;              // degrees per second...
inline constexpr float ROT_SPIN_PER_DIFFICULTY = 5.f;     // ...plus this per difficulty step

// ── Mines and slow zones ──────────────────────────────────────────────────────────────────
inline constexpr int   MINE_COUNT_MIN = 3, MINE_COUNT_VAR = 3;
inline constexpr float MINE_FUSE_MIN = 2.0f;              // must be longer than WARNING_TIME
inline constexpr int   MINE_FUSE_STEPS = 20;
inline constexpr float MINE_FUSE_STEP = 0.12f;
inline constexpr float MINE_EXPLODE_TIME = 0.45f;
inline constexpr int   MINE_EXTRA_DMG = 1;
inline constexpr float MINE_WARN_SPAN = 22.f;
inline constexpr float SLOWZONE_MIN_W = 35.f; inline constexpr int SLOWZONE_W_VAR = 25;
inline constexpr float SLOWZONE_MIN_H = 30.f; inline constexpr int SLOWZONE_H_VAR = 25;
inline constexpr float SLOWZONE_MARGIN = 10.f;
inline constexpr float SLOWZONE_MIN_TIME = 3.f; inline constexpr int SLOWZONE_TIME_VAR = 2;
inline constexpr float SLOWZONE_ACTIVATE_DELAY = 1.6f;    // after the warning has finished
inline constexpr float SLOWZONE_SLOW_FACTOR = 0.35f;

// ── Box split ─────────────────────────────────────────────────────────────────────────────
inline constexpr float BOXSPLIT_TELEGRAPH = 2.4f;
inline constexpr float BOXSPLIT_WARN_TIME = 2.3f;
inline constexpr float BOXSPLIT_WARN_SPAN = 14.f;

// ── Bullet rain, bursts, fans, rings ──────────────────────────────────────────────────────
inline constexpr float RAIN_SPACING = 35.f;               // distance between rain bullets
inline constexpr float RAIN_GAP_W = 60.f, RAIN_GAP_H = 50.f;   // the safe gap (top/bottom rain, left/right rain)
inline constexpr float RAIN_SPEED_MUL = 1.3f;
inline constexpr float RAIN_OFFSCREEN = 30.f;
inline constexpr float CARDINAL_WARN_SPAN = 30.f;
inline constexpr float RADIAL8_SPEED_MUL = 0.9f;
inline constexpr float RADIAL8_WARN_FRAC = 0.55f;
inline constexpr float DIAG_SPACING = 40.f, DIAG_OVERSHOOT = 60.f, DIAG_OFFSCREEN = 30.f;
inline constexpr float DIAG_SIDE_SPEED_MUL = 0.35f, DIAG_FALL_SPEED_MUL = 1.1f;
inline constexpr float RANDOM_RADIAL_MARGIN = 30.f;
inline constexpr float RANDOM_RADIAL_SPEED_MUL = 0.85f;
inline constexpr float BURST_WARN_SPAN = 22.f;
inline constexpr float FAN_OFFSCREEN = 20.f;
inline constexpr float FAN_SPREAD_DEG = 18.f;
inline constexpr float FAN_START_SPEED_MUL = 0.35f;
inline constexpr float FAN_LIFETIME = 5.f;
inline constexpr float FAN_ACCEL = 130.f;
inline constexpr float FAN_MAX_SPEED_MUL = 2.8f;
inline constexpr int   RING_COUNT_MIN = 6, RING_COUNT_VAR = 4;
inline constexpr float RING_SPEED_MUL = 1.1f;
inline constexpr float RING_LIFETIME = 2.f;
inline constexpr float RING_DECEL = -4000.f;
inline constexpr float RING_MIN_SPEED_MUL = 0.2f;

// ── Homing, ricochet, splitter ────────────────────────────────────────────────────────────
inline constexpr float HOMING_TELEGRAPH = 1.2f;
inline constexpr float HOMING_LIFETIME = 5.f;
inline constexpr float HOMING_SPEED_MUL = 0.65f;
inline constexpr float HOMING_ROW_START = 30.f, HOMING_ROW_SPACING = 60.f;
inline constexpr float HOMING_OFFSCREEN = 20.f;
inline const sf::Vector2f RICOCHET_SIZE{ 9.f, 9.f };
inline const sf::Color RICOCHET_COL = pal::c(220, 80, 255);
inline constexpr float RICO_OFFSCREEN = 20.f;
inline constexpr float RICO_SPEED_MUL = 0.55f;
inline constexpr float RICO_VERTICAL_SPEED_MUL = 0.5f;
inline constexpr float RICO_LIFETIME = 7.f;
inline constexpr int   RICO_BULLETS_MIN = 2, RICO_BULLETS_VAR = 3;
inline constexpr int   RICO_BOUNCES_MIN = 3, RICO_BOUNCES_VAR = 3;
inline const sf::Vector2f SPLITTER_SIZE{ 11.f, 11.f };
inline const sf::Color SPLITTER_COL = pal::c(255, 140, 30);
inline constexpr float SPLITTER_SPEED_MUL = 0.7f;
inline constexpr float SPLITTER_LIFETIME = 5.f;
inline constexpr float SPLITTER_SPLIT_MIN = 0.8f;         // seconds until it splits...
inline constexpr float SPLITTER_SPLIT_STEP = 0.1f;        // ...plus 0 to 7 of these
inline constexpr int   SPLITTER_COUNT = 3;                // children per split
inline constexpr float SPLITTER_TELE_EXTRA = 0.2f;
inline constexpr float SPLITTER_WARN_SPAN = 30.f;
inline constexpr int   SPLITTERS_MIN = 2, SPLITTERS_VAR = 2;

// ── Pushing slabs ─────────────────────────────────────────────────────────────────────────
struct LaneSpec { int kMin, kCap; float gapMin, gapSpan, minBar; };   // how a slab pattern lays out its bars
inline constexpr LaneSpec LANES_ROWS{ 2, 4, 28.f, 14.f, 18.f };      // slabs from the sides
inline constexpr LaneSpec LANES_COLUMNS{ 2, 4, 36.f, 18.f, 24.f };   // slabs from the top / bottom
inline constexpr LaneSpec LANES_CASCADE{ 3, 5, 36.f, 14.f, 24.f };
inline constexpr float SLAB_SIDE_THICK = 20.f;
inline constexpr float SLAB_RAIN_THICK = 26.f;
inline constexpr float SLAB_CORRIDOR_THICK = 16.f;
inline constexpr float SLAB_CORRIDOR_SPEED_MUL = 0.85f;
inline constexpr float SLAB_CASCADE_THICK = 22.f;
inline constexpr float SLAB_OFFSCREEN_X = 80.f, SLAB_OFFSCREEN_Y = 50.f, SLAB_CORRIDOR_OFFSCREEN = 40.f;
inline constexpr float CASCADE_STAGGER = 0.28f;           // seconds between slabs
inline constexpr float DOOR_SLAB_THICK = 20.f;
inline constexpr float DOOR_MIN_W = 50.f; inline constexpr int DOOR_W_VAR = 21;
inline constexpr float DOOR_EDGE_MARGIN = 24.f;
inline constexpr int   DOOR_BOTH_ONE_IN = 3;

// ── BLIGHT toxic zones ────────────────────────────────────────────────────────────────────
inline constexpr float TOXIC_COVER_LOW = 0.30f, TOXIC_COVER_MID = 0.45f, TOXIC_COVER_HIGH = 0.55f;   // arena fraction already covered
inline constexpr int   TOXIC_NEW_LOW = 4, TOXIC_NEW_MID = 3, TOXIC_NEW_HIGH = 2;                     // zones added per call
inline constexpr std::size_t TOXIC_MAX_ZONES = 12;
inline constexpr float TOXIC_MIN_W = 55.f; inline constexpr int TOXIC_W_VAR = 60;
inline constexpr float TOXIC_MIN_H = 45.f; inline constexpr int TOXIC_H_VAR = 50;
inline constexpr float TOXIC_MIN_TIME = 7.5f; inline constexpr int TOXIC_TIME_VAR = 4;
inline constexpr int   TOXIC_TARGETED_PERCENT = 40;       // zones that land on top of the player
inline constexpr float TOXIC_LANE = 13.f;                 // free lane kept between zones
inline constexpr float TOXIC_ACTIVATE_DELAY = 1.4f;
inline constexpr float TOXIC_WARN_TIME = 1.3f;
inline constexpr int   TOXIC_SLOWZONE_PERCENT = 35;

// ── ECHO ──────────────────────────────────────────────────────────────────────────────────
inline constexpr int   ECHO_SHOTS_PER_VOLLEY = 2;
inline constexpr float ECHO_OFFSCREEN = 20.f;
inline constexpr float ECHO_WARN_SPAN = 14.f;