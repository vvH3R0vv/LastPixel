#pragma once
// ── Shared internals of the Game implementation (game / phases / patterns / upgrades / hud / sfx) ──
#include "game.h"
#include "constants.h"
#include "keybinds.h"
#include "icons.h"
#include "style.h"
#include "assets.h"
#include "tuning.h"
#include "phase_data.h"
#include "pattern_tuning.h"
#include "hud_layout.h"
#include <SFML/Audio.hpp>
#include <array>
#include <vector>
#include <deque>
#include <string>
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <random>
#include <memory>

// ── Per-run state (shared by every Game source file) ──────────────────────────
// ── Per-run extras (file-local so game.h doesn't need new members) ────────────
inline float        gRunTime = 0.f;
inline float        gGrazeCd = 0.f;
inline int          gScoreTier = 0;     // score / 100, for the milestone pulse
inline float        gScorePulse = 0.f;
inline float        gSendCd = 0.f;   // throttles the subtle "attack sent" tick
inline float        gMirrorTimer = 0.f;   // > 0 while Mirror is reflecting
inline float        gMirrorCd = 0.f;
inline bool         gAbsorbArmed = false; // armed: the next hit (exactly one) heals instead
inline float        gAbsorbCd = 0.f;
inline float        gAbsorbFlash = 0.f;   // 0.5 -> 0 after a hit was absorbed
inline int          gHitCount = 0;        // pacifist: hits taken
inline float        gMirrorSfxCd = 0.f;
inline bool         gPowerArmed = false; // Power Draw: next upgrade gets 2 levels
inline bool         gWasPanic = false;
inline float        gSplitTele = 0.f;   // box-split warning countdown
inline float        gSplitTimer = 0.f;   // > 0 while the box is split
inline bool         gSplitVertical = true;
inline float        gDotCd = 0.f;   // time between toxic-zone ticks
inline float        gVanishTimer = 0.f;
inline float        gVanishCd = 0.f;
inline sf::Vector2f gVanishPos;
inline bool         gStepPlaced = false; // Phase Step: ghost marker is placed
inline bool         gStepKeyWas = false;
inline float        gShadeJitter = 0.f;   // per-attack random shade offset
struct BurstFx { sf::Vector2f pos; float t; float r; };
inline std::vector<BurstFx> gBursts;
inline float        gInvisTimer = 0.f;   // > 0 while Invisible is active
inline float        gInvisCd = 6.f;
inline float        gTimeBuffer = 0.f;
inline bool         gAdaptiveUsed = false; // Adaptive: first hit of the phase already taken
inline bool         gLastFrameSlow = false; // Last Frame is slowing time (blue filter)
inline bool         gPanicActive = false; // one hit from death with Panic owned
inline bool         gBigOrbSpawned = false; // the single bonus orb at ORB_FADE_END
inline float        gCrushCd = 0.f;   // Bulwark vs pushing slabs
inline float        gDeadTimer = 0.f;   // BLIGHT: how long an empty pocket has been safe
inline float        gHitGlow = 0.f;   // screen-edge glow: just got hit (red)
inline float        gLuckyFlash = 0.f;
inline bool         gHurtPending = false; // HP damage taken since shield/regen last looked
inline bool         gShieldPenalized = false;
inline bool         gRegenHit = false;
inline int          gGrazes = 0;
inline int          gOrbsCollected = 0;
inline float        gClearCd = 0.f;
inline float        gClearFlash = 0.f;
inline sf::Vector2f gClearOrigin;
inline std::string  gKiller = "UNKNOWN";
inline int          gPendingSeen = 0;     // last waiting-upgrade count the badge saw
inline int          gPendingDelta = 0;    // +n gained / -n spent (shown as a floating number)
inline float        gPendingPop = 0.f;    // 1 -> 0 pop animation whenever the count changes
inline int          gGrazeHeals = 0;      // how many grazes actually healed this run
inline float        gMusicVol = 100.f;    // smoothed music volume (quieter on the upgrade screen)
inline float        gMusicPitch = 1.f;    // smoothed music speed (1x on the upgrade screen)
inline float        gScoreSweep = 0.f;    // 1 -> 0 colour sweep across the score bar at milestones
inline float        gChargePulse = 0.f;   // 1 -> 0 pulse of the charge bar after an orb pickup
inline float        gPhaseArrive = 0.f;   // 1 -> 0 flash of the arena border when a phase starts
inline int          gLastPhaseI = -1;     // phase seen last frame (to detect a new phase)
struct OrbPart { sf::Vector2f pos, vel; float t, life; };
inline std::vector<OrbPart> gOrbParts;    // orb pickup pop particles
inline std::vector<OrbPart> gOrbRings;    // expanding ring of the pickup pop
struct TrailPt { sf::Vector2f pos; float t, life; };
inline std::vector<TrailPt> gTrail;       // player trail (short; long while dodge-rolling)
inline float                gDeathT = 0.f;      // seconds since you died
inline bool                 gShardsSpawned = false;
inline std::vector<OrbPart> gShards;            // the pixels of the shattered player
inline bool        gAttractMute = false;        // the demo makes no sound
inline float gScoreShown = 0.f;                  // rolling counter shown on screen
inline float gMilestoneBanner = 0.f;             // 1.3 -> 0
inline int   gMilestoneValue = 0;

// ── Seeded random streams: phases and upgrade offers are decided by the run seed ─
inline std::mt19937 gPhaseRng, gDropRng;
inline bool gSfxMuted = false;   // the game mutes sound effects while the M key mute is on

// ── Small helpers ─────────────────────────────────────────────────────────────
inline int phaseRand(int n) { return static_cast<int>(gPhaseRng() % static_cast<unsigned>(n)); }
inline int dropRand(int n) { return static_cast<int>(gDropRng() % static_cast<unsigned>(n)); }
inline void orbPopFx(sf::Vector2f c, bool big, bool tiny) {
    int n = big ? 30 : (tiny ? 6 : 18);
    for (int i = 0; i < n; ++i) {
        float a = static_cast<float>(rand() % 628) / 100.f;
        float sp = (55.f + static_cast<float>(rand() % 95)) * (big ? 1.5f : 1.f);
        float life = 0.45f + static_cast<float>(rand() % 25) / 100.f;
        gOrbParts.push_back({ c, sf::Vector2f(std::cos(a) * sp, std::sin(a) * sp), life, life });
    }
    if (!tiny) gOrbRings.push_back({ c, sf::Vector2f(0.f, 0.f), 0.3f, 0.3f });   // expanding ring
    gChargePulse = big ? 1.f : (tiny ? 0.4f : 0.8f);
}

// Active (key-activated) abilities: chosen once at the start of a run, never offered on level-up.
inline constexpr UpgradeID ACTIVE_UPGRADES[8] = {
    UpgradeID::DODGE_ROLL, UpgradeID::PHASE_STEP, UpgradeID::BULLET_TIME, UpgradeID::SACRIFICE,
    UpgradeID::CLEAR, UpgradeID::MIRROR, UpgradeID::VANISH, UpgradeID::ABSORB
};
inline bool isActiveUpgrade(UpgradeID id) { return UPGRADE_DEFS[static_cast<int>(id)].active; }
inline void sfx(int id, float vol = 100.f) { if (!gAttractMute) playSfx(id, vol); }

// ── Seeded attacks and orbs ───────────────────────────────────────────────────
// Every spawn "event" (the Nth attack pattern, the Nth orb, ...) gets its OWN random stream, built
// from (run seed, kind of event, how many events of that kind came before). So the Nth pattern or orb
// is identical on every run of the same seed, even when frame timing or the player's movement differs.
enum EventKind : unsigned { EV_PATTERN = 1, EV_LASER, EV_CROSS_LASER, EV_ORB, EV_BIG_ORB, EV_TOXIC, EV_KIND_COUNT };
inline std::mt19937 gEventRng;
inline unsigned     gEventCount[EV_KIND_COUNT] = {};
inline int  prand() { return static_cast<int>(gEventRng() & 0x7fffffffu); }   // use instead of rand() inside spawn code
inline void reseedEvent(std::uint32_t runSeed, unsigned kind) {
    std::seed_seq s{ runSeed, kind, gEventCount[kind]++ };
    gEventRng.seed(s);
}

// ── Functions shared between source files ─────────────────────────────────────
void sfxInit();                                                                         // sfx.cpp
bool powerDoubles(const std::array<int, UPGRADE_COUNT>& counts, UpgradeID id);          // upgrades.cpp
std::vector<std::string> upgradeChangeLines(UpgradeID id, int lvl, int cap);            // upgrades.cpp (tooltips)