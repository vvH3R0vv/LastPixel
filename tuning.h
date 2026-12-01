#pragma once
#include "style.h"
// ── Tuning: every gameplay number that an upgrade, a tooltip or the balance depends on ──
// One place. The gameplay code and the upgrade-screen tooltips both read these constants,
// so what the screen says and what the game does cannot drift apart.

// Tuning constants
inline constexpr int MAX_BULLET_DMG = 5;    // damage stops scaling here
inline constexpr float LASER_W = 16.f; // thickness of a normal laser beam
inline constexpr float ROT_LASER_W = 14.f; // thickness of the rotating beam

// New upgrades
inline constexpr float CLEAR_CDS[] = { 45.f, 32.f, 22.f };   // [C] clear cooldown per level
inline constexpr float GRAZE_HEAL_CHANCE[] = { 10.f, 16.f, 22.f };   // % chance per graze to heal 1 HP
inline constexpr float GRAZE_COOLDOWN = 0.5f;                   // min seconds between grazes
inline constexpr float GRAZE_MARGIN = 8.f;                    // px around the player that counts
inline constexpr float MIN_SPAWN_GAP = 0.55f;                   // fastest pattern rate (seconds between patterns)
inline constexpr float LUCKY_CHANCE[] = { 5.f, 8.f, 11.f };      // % chance to negate a hit
inline constexpr float RES_INV[] = { 0.7f, 0.9f, 1.1f };    // invincibility after a hit (s)
inline constexpr float INVIS_DUR[] = { 2.0f, 2.8f, 3.6f };    // how long Invisible lasts
inline constexpr float INVIS_PERIOD[] = { 14.f, 12.f, 10.f };    // time between Invisible starts
inline constexpr float BUFFER_DUR[] = { 0.3f, 0.45f, 0.6f };   // Time Buffer slow length (real seconds)
inline constexpr float BUFFER_SCALE = 0.5f;                    // game speed during Time Buffer
inline constexpr float LASTFRAME_SCALE[] = { 0.9f, 0.85f, 0.8f }; // game speed when one hit from death
inline constexpr float ORB_FADE_START = 2000.f;                  // score where orbs start getting rarer
inline constexpr float ORB_FADE_END = 3000.f;                  // score where orbs stop spawning entirely
inline constexpr float VANISH_MOVE_MUL = 0.12f;                  // movement speed while vanished
inline constexpr float VANISH_DUR[] = { 2.0f, 2.8f, 3.6f };   // how long Vanish lasts
inline constexpr float VANISH_CDS[] = { 16.f, 13.f, 10.f };    // Vanish cooldown (from activation)
inline constexpr float AURA_R[] = { 22.f, 28.f, 34.f };    // Slow Aura half-size (px)
inline constexpr float AURA_MUL[] = { 0.68f, 0.58f, 0.5f };    // speed of shots inside the aura
inline constexpr float MIRROR_DUR[] = { 0.8f, 1.1f, 1.4f };   // how long Mirror reflects
inline constexpr float MIRROR_CDS[] = { 14.f, 11.f, 8.f };     // Mirror cooldown (from activation)
inline constexpr float PS_DURATIONS[] = { 1.6f, 2.4f, 3.2f };  // Phase Sight window per level (seconds)
inline constexpr float PHASE_TRANSITION_LEN = 2.0f;             // length of the phase-shift transition
inline constexpr float PUSH_SPEED_MUL = 0.8f;                   // pushing slabs are a bit slower
inline constexpr float SAC_CHARGE[] = { 35.f, 50.f, 70.f };   // charge gained per Sacrifice level
inline constexpr float SCATTER_CHARGE_MUL = 0.12f;              // mini-orb charge vs a normal orb
inline constexpr float SHIELD_SHORT[] = { 10.f, 8.f, 6.f };      // shield recharge if you stay unhurt the whole time
inline constexpr float SHIELD_LONG[] = { 16.f, 13.f, 10.f };     // ...and if you get hurt while it recharges
inline constexpr float REGEN_SLOW_MUL = 1.7f;                   // regen interval multiplier if hurt during the interval
inline constexpr float ORB_MAGNET_R[] = { 50.f, 62.f, 76.f };  // Orb Magnet field half-size (px) per level

// ── Death sequence ────────────────────────────────────────────────────────────
inline constexpr float DEATH_FREEZE = 0.28f;        // the final frame stays frozen this long
inline constexpr float DEATH_FLASH = 0.30f;         // white flash right after the freeze
inline constexpr float DEATH_RESULTS_AT = 1.8f;     // results screen starts fading in
inline constexpr float DEATH_RESULTS_FADE = 0.45f;
inline constexpr int DEATH_SHARD_GRID = 5;        // the player shatters into 5x5 pixels
inline constexpr float DEATH_SHARD_LIFE = 1.4f;

// ── Attract mode (the demo "player") ──────────────────────────────────────────
inline constexpr float ATTRACT_SPEED = 140.f;
inline constexpr float ATTRACT_CENTER_PULL = 0.004f;
inline constexpr float ATTRACT_DODGE_RADIUS = 90.f;
inline constexpr float ATTRACT_DODGE_PUSH = 60.f;
inline constexpr float ATTRACT_LOOP_SECONDS = 70.f;

// ── Score display ─────────────────────────────────────────────────────────────
inline constexpr float SCORE_TIER_STEP = 1000.f;     // score colour changes every 1000
inline constexpr int SCORE_BANNER_EVERY = 5;       // milestone banner every 500 (5 x 100)
inline constexpr float SCORE_BANNER_TIME = 1.3f;

// ── Added with the data-driven pass: values that used to be inline literals or local copies ──
inline constexpr float DODGE_COOLS[] = { 3.5f, 2.5f, 1.8f };      // Dodge Roll cooldown per level (s)
inline constexpr float DODGE_SPEED = 320.f;                       // Dodge Roll dash speed (px/s)
inline constexpr float DODGE_TIME = 0.15f;                        // ...and how long it lasts (dash = speed x time)
inline constexpr float STEP_COOLS[] = { 8.f, 6.f, 4.f };          // Phase Step cooldown per level (s)
inline constexpr float BT_DURATIONS[] = { 1.5f, 2.0f, 2.5f };     // Bullet Time length per level (s)
inline constexpr float BT_COOLS[] = { 12.f, 9.f, 6.f };           // Bullet Time cooldown per level (s)
inline constexpr float BULLET_TIME_SCALE = 0.2f;                  // shots and lasers run at this speed during Bullet Time
inline constexpr int   SACRIFICE_HP_COST = 5;                     // max HP spent per Sacrifice
inline constexpr int   SACRIFICE_HEAL = 5;                        // HP healed per Sacrifice
inline constexpr int   HEAL_AMOUNT = 10;                          // the free "+10 HP" pick
inline constexpr int   HP_MAX_STEP = 5;                           // the "+5 MAX HP" pick
inline constexpr float SHRINK_SCALE = 0.65f;                      // Shrink: player size multiplier
inline constexpr float ORB_CHARGE_BASE = 25.f;                    // charge per orb with no Orb Charge (100 = one level-up)
inline constexpr float ORB_CHARGE_STEP = 5.f;                     // ...plus this per Orb Charge level
inline constexpr float GLASS_ORB_MUL = 2.f;                       // Glass: orbs give this much more charge
inline constexpr int   GLASS_MAX_HP = 5;                          // Glass: max HP is locked here
inline constexpr float REGEN_INTERVALS[] = { 5.f, 3.5f, 2.5f };   // HP Regen: seconds per HP per level
inline constexpr float REGEN_BASE_INTERVAL = 9.f;                 // passive regen with no upgrade
inline constexpr float SHIELD_START_RECHARGE[] = { 12.f, 9.f, 7.f };   // recharge when the shield is first picked / used
inline constexpr float BURST_R[] = { 40.f, 56.f, 74.f };          // Burst: clear radius per level (px)
inline constexpr float ORB_PULL_SPEED = 34.f;                     // Orb Magnet: how fast orbs drift in (px/s)
inline constexpr float BASE_INVULN_TIME = 0.5f;                   // invincibility after a hit with no Resilience (s)
inline constexpr int   SCATTER_MINI_PER_LEVEL = 1;                // Scatter: extra mini orbs per level
inline constexpr float ADAPTIVE_FIRST_MUL = 1.5f;                 // Adaptive: first hit of a phase x this (rounded up)
inline constexpr int   ADAPTIVE_REST_REDUCTION = 1;               // ...every other hit does this much less
inline constexpr int   BULWARK_EXTRA_DMG = 1;                     // Bulwark: every shot does this much more

// Per-level values the tooltips show (derived from the constants above, so nothing is typed twice)
inline constexpr float ORB_CHARGE_PER_ORB[3] = { ORB_CHARGE_BASE + ORB_CHARGE_STEP, ORB_CHARGE_BASE + 2 * ORB_CHARGE_STEP, ORB_CHARGE_BASE + 3 * ORB_CHARGE_STEP };
inline constexpr float SCATTER_MINI_ORBS[3] = { 1.f * SCATTER_MINI_PER_LEVEL, 2.f * SCATTER_MINI_PER_LEVEL, 3.f * SCATTER_MINI_PER_LEVEL };

inline constexpr float ATTRACT_ZOOM = 0.55f;   // attract mode: the arena is drawn this much closer (smaller = bigger on screen)

// ── Absorb (active): the next hit inside the window heals you instead ──
inline constexpr float ABSORB_COOLS[] = { 26.f, 21.f, 16.f };     // cooldown per level (s); it starts when the hit is absorbed
inline constexpr float ABSORB_IFRAMES[] = { 0.5f, 0.8f, 1.1f };   // invincibility after absorbing, per level (s)

// ── Classic and pacifist ──
inline constexpr int   CLASSIC_ORB_HEAL = 1;                      // HP an orb heals in classic
inline constexpr float CLASSIC_ORB_FADE_CAP = 0.5f;               // classic orbs never thin out past this (0 = full rate, 1 = none)
inline constexpr int   PACIFIST_HP = 99;                          // the hidden HP pool that is topped up every frame
inline const sf::Color CLASSIC_ORB_COL = pal::GREEN();