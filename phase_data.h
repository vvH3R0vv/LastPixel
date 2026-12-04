#pragma once
// ── Phases and patterns as data ──────────────────────────────────────────────────────────
// One table describes every phase: its name, colour, one-line description, whether it is playable
// and which attack patterns it draws from. The menu, the HUD and the pattern spawner all read it.
#include "style.h"
#include <array>
#include <vector>

// Every attack pattern the spawner knows (31 was removed together with the Swarm phase).
enum Pat : int {
    PAT_CORNER_SHOTS = 0,
    PAT_WALL_RAIN_TOP = 1, PAT_WALL_RAIN_BOTTOM = 2, PAT_WALL_RAIN_LEFT = 3, PAT_WALL_RAIN_RIGHT = 4,
    PAT_CARDINAL_BURST = 5,        // 4-way burst (no phase uses it right now)
    PAT_RADIAL_8 = 6,              // 8-way radial burst
    PAT_DIAGONAL_RAIN_DOWN = 7, PAT_DIAGONAL_RAIN_UP = 8,
    PAT_RANDOM_RADIAL = 9,
    PAT_PUSH_SIDES = 10, PAT_PUSH_RAIN = 11, PAT_PUSH_CORRIDORS = 12,   // pushing slabs
    PAT_HOMING_TRIO = 13,
    PAT_MINES = 14,
    PAT_CROSS_LASER = 15,
    PAT_SLOW_ZONE = 16,
    PAT_ACCEL_FAN = 17,            // accelerating 5-way fan (hot orange)
    PAT_DECEL_RING = 18,           // decelerating ring (cool blue)
    PAT_RICOCHET = 19,
    PAT_SPLITTER = 20,
    PAT_SINGLE_LASER = 21, PAT_HALF_LASER = 22, PAT_ROTATING_LASER = 23, PAT_LASER_SERIES = 24,
    PAT_DOOR_WALL = 25, PAT_CASCADE = 26, PAT_COMB = 27,
    PAT_TOXIC_ZONES = 28,          // BLIGHT
    PAT_ECHO_SHOTS = 29,           // ECHO
    PAT_BOX_SPLIT = 30,
    PAT_AIMED_LASER = 32,          // STORM: locks onto where you stand
    PAT_TIDE_WAVE = 33,            // TIDE: a wall of shots with a wavy front and one gap
    PAT_TIDE_RIPPLE = 34,          // TIDE: rings that follow each other out from one point
    PAT_ROOT_GROW = 35,            // ROOT: thin roots creep in from an edge, stop and linger
    PAT_SPORES = 36                // ROOT: a burst of shots that slow to a stop and linger
};

struct PhaseDef {
    const char* name;
    const char* desc;       // one line, shown in the menu and on the HUD
    sf::Color        color;
    bool             playable;   // false: a placeholder (listed in the menu, never played)
    std::vector<int> pool;       // patterns this phase draws from; a repeated entry = a higher chance
};

// Index = PhaseType (BLITZ, LASER, HUNT, SIEGE, FRACTURE, VOID, BLIGHT, ECHO, TIDE, ROOT)
inline const std::array<PhaseDef, 10> PHASES = { {
    { "TEARS",    "bullet rain + scatter",  pal::CYAN(),   true,
        { PAT_WALL_RAIN_TOP, PAT_WALL_RAIN_BOTTOM, PAT_WALL_RAIN_LEFT, PAT_WALL_RAIN_RIGHT, PAT_RADIAL_8,
          PAT_DIAGONAL_RAIN_DOWN, PAT_DIAGONAL_RAIN_UP, PAT_RANDOM_RADIAL, PAT_ACCEL_FAN } },
    { "STORM",    "lasers + coverage",      pal::YELLOW(), true,
        { PAT_CROSS_LASER, PAT_CROSS_LASER, PAT_CROSS_LASER, PAT_SINGLE_LASER, PAT_SINGLE_LASER, PAT_HALF_LASER,
          PAT_LASER_SERIES, PAT_LASER_SERIES, PAT_LASER_SERIES, PAT_AIMED_LASER, PAT_AIMED_LASER } },
    { "HUNT",     "homing + slow zones",    pal::RED(),    true,
        { PAT_RANDOM_RADIAL, PAT_HOMING_TRIO, PAT_HOMING_TRIO, PAT_DECEL_RING } },
    { "SIEGE",    "push walls + mines",     pal::ORANGE(), true,
        { PAT_PUSH_SIDES, PAT_PUSH_RAIN, PAT_PUSH_CORRIDORS, PAT_MINES, PAT_DOOR_WALL, PAT_DOOR_WALL, PAT_CASCADE, PAT_COMB } },
    { "FRACTURE", "splitting + bouncing",   pal::PURPLE(), true,
        { PAT_RICOCHET, PAT_SPLITTER, PAT_BOX_SPLIT } },
    { "VOID",     "ricochet + snipes",      pal::PALE(),   true,
        { PAT_CORNER_SHOTS, PAT_CORNER_SHOTS, PAT_HOMING_TRIO, PAT_RICOCHET } },
    { "BLIGHT",   "toxic zones, no regen",  pal::GREEN(),  true,  { PAT_TOXIC_ZONES } },
    { "ECHO",     "tight box + snipes",     pal::PINK(),   true,  { PAT_ECHO_SHOTS } },
    { "TIDE",     "waves + ripples",        pal::DKBLUE(),  true,
        { PAT_TIDE_WAVE, PAT_TIDE_WAVE, PAT_TIDE_WAVE, PAT_TIDE_RIPPLE, PAT_TIDE_RIPPLE } },
    { "ROOT",     "roots + spores",         pal::DKGREEN(), true,
        { PAT_ROOT_GROW, PAT_ROOT_GROW, PAT_ROOT_GROW, PAT_SPORES, PAT_SPORES } },
} };

// Order the phases are listed in the menu: a colour progression (red > orange > yellow > green >
// dark green > cyan > dark blue > purple > pink > white). Values are phase indices.
inline constexpr int PHASE_DISPLAY_ORDER[10] = { 2, 3, 1, 6, 9, 0, 8, 4, 7, 5 };