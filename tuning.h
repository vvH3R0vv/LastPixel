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
inline constexpr float BUFFER_DUR[] = { 0.6f, 0.9f, 1.2f };   // Time Buffer slow length (real seconds): a gentle slow-down that lasts longer
inline constexpr float BUFFER_SCALE = 0.7f;                    // game speed during Time Buffer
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
inline constexpr int   GLASS_DMG_MUL = 2;                         // Glass: every hit does this much more damage
inline constexpr float REGEN_INTERVALS[] = { 5.f, 3.5f, 2.5f };   // HP Regen: seconds per HP per level
inline constexpr float REGEN_BASE_INTERVAL = 9.f;                 // passive regen with no upgrade
inline constexpr float SHIELD_START_RECHARGE[] = { 12.f, 9.f, 7.f };   // recharge when the shield is first picked / used
inline constexpr float BURST_R[] = { 60.f, 85.f, 110.f };         // Burst: clear radius per level (px) - a shockwave when you are hit
inline constexpr float BURST_CDS[] = { 25.f, 20.f, 15.f };        // Burst: cooldown per level (s), starts when it fires
inline constexpr float ORB_PULL_SPEED = 34.f;                     // Orb Magnet: how fast orbs drift in (px/s)
inline constexpr float BASE_INVULN_TIME = 0.5f;                   // invincibility after a hit with no Resilience (s)
inline constexpr int   SCATTER_MINI_PER_LEVEL = 1;                // Scatter: extra mini orbs per level
inline constexpr int   ADAPTIVE_FIRST_MAX_DMG = 1;                // Adaptive: the first hit of every phase deals at most this much
inline constexpr int   BULWARK_EXTRA_DMG = 1;                     // Bulwark: every shot does this much more

// ── Reworked upgrades ──
inline constexpr int   SCATTER_ORBS = 3;                          // Scatter: an orb spawns as this many smaller orbs...
inline constexpr float SCATTER_ORB_SIZE = 8.f;                    // ...of this size (a normal orb is 12; 7 = a Scavenger-shrunk Scatter orb)
inline constexpr float SCATTER_VALUE[3] = { 1.2f, 1.4f, 1.6f };   // ...worth this much in total (each is a third of it)
inline constexpr float MOMENTUM_STEP_TIME = 4.f;                  // Momentum: seconds without a hit per combo step
inline constexpr float MOMENTUM_MAX_STACKS[3] = { 5.f, 8.f, 12.f };   // Momentum: combo cap per level
inline constexpr float MOMENTUM_PER_STACK = 0.05f;                // Momentum: +5% orb charge per combo step
inline constexpr float STIM_DUR[3] = { 3.f, 4.f, 5.f };           // Stim: seconds of speed per level
inline constexpr float STIM_CDS[3] = { 26.f, 22.f, 18.f };        // Stim: cooldown per level (s), counted from the moment you use it
inline constexpr float STIM_SPEED[3] = { 1.25f, 1.35f, 1.45f };   // Stim: movement speed multiplier per level
inline constexpr int   STIM_HEAL = 10;                            // Stim: HP healed on use (up to your max HP)
inline constexpr int   STIM_COST = 5;                             // Stim: HP lost when the speed ends (never below 1)
inline constexpr float STIM_ORB_MUL = 0.75f;                      // Stim: orbs are worth this much while the speed lasts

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