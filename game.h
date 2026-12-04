#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <vector>
#include <string>
#include <array>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include "player.h"
#include "attack.h"
#include "laser.h"
#include "orb.h"
#include "warning.h"
#include "style.h"

// ── Phase system ──────────────────────────────────────────────────────────────
// Order = phase index (used by forcedPhase, the scores file and the leaderboards).
// The menu shows them in a colour-progression order instead (see PHASE_ORDER in menu.cpp).
//   BLITZ    "TEARS"     cyan
//   LASER    "STORM"     yellow
//   HUNT     "HUNT"      red
//   SIEGE    "SIEGE"     orange
//   FRACTURE "FRACTURE"  purple
//   VOID     "VOID"      white
//   BLIGHT   "BLIGHT"    green
//   ECHO     "ECHO"      pink
//   TIDE     "TIDE"      dark blue
//   ROOT     "ROOT"      dark green
enum class PhaseType { BLITZ, LASER, HUNT, SIEGE, FRACTURE, VOID, BLIGHT, ECHO, TIDE, ROOT };

// ── Upgrade catalogue ─────────────────────────────────────────────────────────
// Only ONE active ability (key-activated) is chosen per run, in the pre-game draft.
// New ids go at the END (before COUNT): the leaderboard stores upgrades by id.
enum class UpgradeID {
    HEAL_10,        // DISABLED: +10 HP (no cap)
    HP_MAX,         // +5 Max HP, no healing (no cap)
    SHIELD,         // Absorbs one hit, recharges over time  (cap 3)
    PHASE_SIGHT,    // Invincible during the last seconds of every phase (cap 3)
    DODGE_ROLL,     // [active] Key-activated dash with i-frames (cap 3)
    HP_REGEN,       // Faster passive HP recovery (cap 3)
    ORB_CHARGE,     // Every orb gives +5% more charge per level (cap 3)
    PHASE_STEP,     // [active] Mark a spot, then teleport back to it (cap 3)
    MOMENTUM,       // A combo that grows while you stay unhurt and adds to orb charge; a hit resets it (cap 3)
    LAST_STAND,     // Survive one lethal hit at 1 HP (cap 1)
    BULLET_TIME,    // [active] Slow all projectiles briefly (cap 3)
    SHRINK,         // 35% smaller player (cap 1)
    SACRIFICE,      // [active] Trade 5 max HP for charge (cap 3)
    CLEAR,          // [active] Wipes all shots, mines and lasers (cap 3)
    GRAZE,          // DISABLED: near misses may heal 1 HP (cap 3)
    SCATTER,        // Every orb spawns as 3 smaller orbs worth 1.2x / 1.4x / 1.6x in total (cap 3)
    ORB_MAGNET,     // Orbs slowly drift toward the player (cap 3)
    MIRROR,         // DISABLED [active]: reflects shots that touch you for a short time (cap 3)
    PANIC,          // At 1 HP, every active ability fires automatically (cap 1)
    POWER_DRAW,     // One time: your next upgrade gets 2 levels (cap 1)
    BULWARK,        // DISABLED: immune to slow zones and pushes, but every hit does +1 damage (cap 1)
    SLOW_AURA,      // Shots extremely close to you move slower (cap 3)
    VANISH,         // [active] Disappear (untouchable); aimed + homing shots miss you (cap 3)
    BURST,          // Taking a hit fires a shockwave that clears nearby shots, then a cooldown (cap 3)
    LUCKY,          // Small chance to negate a hit (cap 3)
    RESILIENCE,     // Longer invincibility frames after a hit (cap 3)
    INVISIBLE,      // DISABLED: now and then you turn invisible; aimed + homing shots miss you (cap 3)
    ADAPTIVE,       // The first hit of every phase deals at most 1 damage (cap 1)
    TIME_BUFFER,    // Time slows (a little) for a while when you get hit (cap 3)
    DIMENSIONAL,    // Walls wrap you to the opposite side, and touching a wall costs nothing (cap 1)
    LAST_FRAME,     // Time slows while one hit from death (cap 3)
    SCAVENGER,      // Orbs never despawn: they shrink and give 3/4 value (cap 1)
    GLASS,          // You take 2x damage, orbs give 2x charge (cap 1)
    ABSORB,         // [active] Arms a one-hit buffer: the next hit heals you for its damage instead (cap 3)
    STIM,           // [active] Heal 10 now, move faster for a while, lose 5 HP when it ends; orbs worth 0.75x meanwhile (cap 3)
    COUNT
};
inline constexpr int UPGRADE_COUNT = static_cast<int>(UpgradeID::COUNT);

// ── Upgrade metadata ──────────────────────────────────────────────────────────
struct UpgradeDef {
    const char* name;
    const char* line2;
    int         cap;               // 0 = unlimited
    bool        enabled = true;    // false: kept in the code, never offered
    bool        active = false;    // key-activated ability (one is picked in the draft)
};
// The 8 active abilities offered in the start-of-run draft, in card order (Stim took Mirror's place).
inline constexpr UpgradeID DRAFT_ACTIVES[8] = {
    UpgradeID::DODGE_ROLL, UpgradeID::PHASE_STEP, UpgradeID::BULLET_TIME, UpgradeID::SACRIFICE,
    UpgradeID::CLEAR, UpgradeID::STIM, UpgradeID::VANISH, UpgradeID::ABSORB };

inline constexpr UpgradeDef UPGRADE_DEFS[UPGRADE_COUNT] = {
    { "+10 HP",       "",              0, false },
    { "+5 MAX HP",    "",              0 },
    { "SHIELD",       "ABSORB HIT",    3 },
    { "PHASE SIGHT",  "SAFE AT END",   3 },
    { "DODGE ROLL",   "DASH [E]",      3, true, true },
    { "HP REGEN",     "PASSIVE HEAL",  3 },
    { "ORB CHARGE",   "MORE PER ORB",  3 },
    { "PHASE STEP",   "MARK & TP [Q]", 3, true, true },
    { "MOMENTUM",     "NO-HIT COMBO",  3 },
    { "LAST STAND",   "SURVIVE ONCE",  1 },
    { "BULLET TIME",  "SLOW [R]",      3, true, true },
    { "SHRINK",       "TURN SMALL",    1 },
    { "SACRIFICE",    "CONVERT HP [F]",3, true, true },
    { "CLEAR",        "WIPE ALL [C]",  3, true, true },
    { "GRAZE",        "GRAZE: MAY HEAL",  3, false },
    { "SCATTER",      "3 SMALL ORBS",  3 },
    { "ORB MAGNET",   "PULLS ORBS IN", 3 },
    { "MIRROR",       "REFLECT [V]",   3, false, true },
    { "PANIC",        "AUTO AT 1 HP",  1 },
    { "POWER DRAW",   "NEXT PICK x2",  1 },
    { "BULWARK",      "NO PUSH, +1 DMG", 1, false },
    { "SLOW AURA",    "SLOW NEAR SHOTS", 3 },
    { "VANISH",       "UNTOUCHABLE [X]", 3, true, true },
    { "BURST",        "SHOCKWAVE ON HIT", 3 },
    { "LUCKY",        "RARE NEGATE HIT", 3 },
    { "RESILIENCE",   "LONGER I-FRAMES", 3 },
    { "INVISIBLE",    "SNIPES MISS YOU", 3, false },
    { "ADAPTIVE",     "1ST HIT MAX 1", 1 },
    { "TIME BUFFER",  "SLOW ON HIT",   3 },
    { "DIMENSIONAL",  "FREE WALL WRAP", 1 },
    { "LAST FRAME",   "SLOW NEAR DEATH", 3 },
    { "SCAVENGER",    "ORBS STAY, SHRINK", 1 },
    { "GLASS",        "2x DMG, 2x ORBS", 1 },
    { "ABSORB",       "HEAL NEXT HIT [E]", 3, true, true },
    { "STIM",         "HEAL + SPEED",  3, true, true },
};

// ── Slow zone ─────────────────────────────────────────────────────────────────
struct SlowZone {
    sf::RectangleShape shape;
    float timer;
    float maxTimer;
    float slowFactor;
    float activateDelay;   // counts down before the zone becomes active
    sf::Color col;         // zone colour (a shade of the current phase colour)

    SlowZone(sf::Vector2f pos, sf::Vector2f sz, float dur,
        float delay = 0.f, float factor = 0.35f,
        sf::Color c = pal::c(60, 255, 180))
        : timer(dur), maxTimer(dur), slowFactor(factor), activateDelay(delay), col(c)
    {
        shape.setSize(sz);
        shape.setPosition(pos);
        shape.setFillColor(sf::Color(col.r, col.g, col.b, 45));
        shape.setOutlineColor(sf::Color(col.r, col.g, col.b, 120));
        shape.setOutlineThickness(1.5f);
    }

    void update(float dt) {
        if (activateDelay > 0.f) { activateDelay -= dt; return; }
        timer -= dt;
    }

    void draw(sf::RenderWindow& win) {
        // Don't render until active so the zone doesn't appear before warnings end
        if (activateDelay > 0.f || timer <= 0.f) return;
        float alpha = std::min(1.f, timer);
        shape.setFillColor(sf::Color(col.r, col.g, col.b, static_cast<uint8_t>(45.f * alpha)));
        shape.setOutlineColor(sf::Color(col.r, col.g, col.b, static_cast<uint8_t>(120.f * alpha)));
        win.draw(shape);
    }

    bool isActive() const { return activateDelay <= 0.f && timer > 0.f; }
    bool isDead()   const { return activateDelay <= 0.f && timer <= 0.f; }

    bool contains(sf::FloatRect pb) const {
        return shape.getGlobalBounds().findIntersection(pb).has_value();
    }
};

// ── Mine ──────────────────────────────────────────────────────────────────────
struct Mine {
    sf::RectangleShape shape;
    float           fuseTimer;
    float           explodeTimer;
    float           explodeDuration;
    bool            active = false;  // becomes true once fuseTimer winds down enough
    bool            exploding = false;
    bool            dead = false;
    int             dmg;
    float           baseSize;
    float           explodeSize;
    float           totalFuse;  // original fuse duration, used to compute elapsed time
    sf::Vector2f    center;

    // The mine becomes hittable once this many seconds have elapsed (warning duration + buffer).
    static constexpr float ACTIVATE_AFTER = 1.6f;

    Mine(sf::Vector2f pos, float fuse, float explodeDur, int damage,
        float baseS = 12.f, float explodeS = 56.f)
        : fuseTimer(fuse), explodeTimer(explodeDur), explodeDuration(explodeDur),
        dmg(damage), baseSize(baseS), explodeSize(explodeS), center(pos),
        totalFuse(fuse)
    {
        shape.setSize({ baseS, baseS });
        shape.setOrigin({ baseS * 0.5f, baseS * 0.5f });
        shape.setPosition(pos);
        shape.setFillColor(pal::c(255, 80, 30, 60));   // dim until active
        shape.setOutlineColor(pal::c(255, 200, 60, 60));
        shape.setOutlineThickness(2.f);
    }

    void update(float dt) {
        if (dead) return;
        if (!exploding) {
            fuseTimer -= dt;

            // Activate once warning clears (ACTIVATE_AFTER seconds elapsed)
            float elapsed = totalFuse - fuseTimer;
            if (!active && elapsed >= ACTIVATE_AFTER) active = true;

            // Pulse size while armed
            float pulse = std::sin(fuseTimer * 8.f) * 2.f + baseSize;
            shape.setSize({ pulse, pulse });
            shape.setOrigin({ pulse * 0.5f, pulse * 0.5f });
            shape.setPosition(center);

            // Fade from dim to full brightness as the mine activates
            float fadeT = std::min(1.f, std::max(0.f, (elapsed - ACTIVATE_AFTER) / 0.3f));
            uint8_t brightness = static_cast<uint8_t>(60 + 195 * fadeT);
            shape.setFillColor(sf::Color(255, 80, 30, brightness));
            shape.setOutlineColor(sf::Color(255, 200, 60, brightness));

            if (fuseTimer <= 0.f) startExplode();
        }
        else {
            explodeTimer -= dt;
            float prog = 1.f - std::max(0.f, explodeTimer / explodeDuration);
            float s = baseSize + (explodeSize - baseSize) * prog;
            shape.setSize({ s, s });
            shape.setOrigin({ s * 0.5f, s * 0.5f });
            shape.setPosition(center);
            uint8_t a = static_cast<uint8_t>(220.f * std::max(0.f, explodeTimer / explodeDuration));
            shape.setFillColor(sf::Color(255, 80, 30, a));
            shape.setOutlineColor(sf::Color(255, 200, 60, a));
            if (explodeTimer <= 0.f) dead = true;
        }
    }

    void startExplode() {
        exploding = true;
        shape.setFillColor(pal::c(255, 80, 30, 220));
    }

    void draw(sf::RenderWindow& win) { if (!dead) win.draw(shape); }

    bool hitsPlayer(sf::FloatRect pb) const {
        if (dead || exploding) return false;
        return shape.getGlobalBounds().findIntersection(pb).has_value();
    }

    bool isDead() const { return dead; }
};

// ── Path telegraph (shows where a splitting bullet will travel / split) ───────
struct PathTele {
    sf::Vector2f a, b;
    float        timer, maxTimer;
    sf::Color    col;
    bool         marker = false;   // draw a small square at b (the split point)
};

// ── Toxic zone (BLIGHT phase): hurts over time while you stand in it ──────────
struct DotZone {
    sf::RectangleShape shape;
    float timer, maxTimer, activateDelay;

    DotZone(sf::Vector2f pos, sf::Vector2f sz, float dur, float delay)
        : timer(dur), maxTimer(dur), activateDelay(delay)
    {
        shape.setSize(sz);
        shape.setPosition(pos);
        shape.setOutlineThickness(1.5f);
    }
    void update(float dt) {
        if (activateDelay > 0.f) { activateDelay -= dt; return; }
        timer -= dt;
    }
    void draw(sf::RenderWindow& win, float t) {
        if (timer <= 0.f) return;
        if (activateDelay > 0.f) {   // telegraph: faint outline only
            shape.setFillColor(pal::c(60, 230, 90, 14));
            shape.setOutlineColor(pal::c(110, 255, 130, 90));
        }
        else {
            float fade = std::min(1.f, timer / 0.6f);
            float pulse = 0.75f + 0.25f * std::sin(t * 6.f);
            shape.setFillColor(sf::Color(60, 230, 90, static_cast<uint8_t>(80.f * pulse * fade)));
            shape.setOutlineColor(sf::Color(130, 255, 150, static_cast<uint8_t>(200.f * fade)));
        }
        win.draw(shape);
    }
    bool isActive() const { return activateDelay <= 0.f && timer > 0.f; }
    bool isDead()   const { return activateDelay <= 0.f && timer <= 0.f; }
    bool contains(sf::FloatRect pb) const {
        return shape.getGlobalBounds().findIntersection(pb).has_value();
    }
};

// ── Color constants ───────────────────────────────────────────────────────────
inline const sf::Color COL_MINE = pal::c(255, 80, 30);
inline const sf::Color COL_SLOW = pal::c(60, 255, 180);
inline const sf::Color COL_ACCEL = pal::c(255, 100, 20);   // hot orange
inline const sf::Color COL_DECEL = pal::c(80, 140, 255);   // cool blue

// ── Sound effect ids (played with playSfx, defined in game.cpp) ───────────────
enum Snd {
    SND_HIT, SND_ORB, SND_ORB_SMALL, SND_ROLL, SND_STEP, SND_BTIME,
    SND_SACRIFICE, SND_SHIELD, SND_CLEAR, SND_GRAZE, SND_LASTSTAND, SND_DEATH,
    SND_TYPE, SND_BACKSPACE, SND_START, SND_UI, SND_PICK, SND_READY,
    SND_SEND, SND_LASER, SND_MINE, SND_PHASE, SND_ORB_SPAWN, SND_SHRINK,
    SND_REGEN, SND_PAUSE, SND_SLOW, SND_MIRROR, SND_PANIC, SND_VANISH, SND_BURST, SND_LUCKY,
    SND_COUNT
};
void playSfx(int id, float vol = 100.f);
void menuTune(bool wanted, bool muted, float dt);   // the soft looping tune behind the menu: fades in / out (call every frame)

class Game {
public:
    Player               player;
    std::vector<Attack>  attacks;
    std::vector<Laser>   lasers;
    std::vector<Orb>     orbs;
    std::vector<Warning> warnings;
    std::vector<PathTele> pathTeles;
    std::vector<DotZone>  dotZones;      // BLIGHT: toxic zones
    std::vector<Mine>    mines;
    std::vector<SlowZone> slowZones;
    sf::FloatRect        box;
    sf::Font             font;
    bool                 fontLoaded;
    sf::Music            music;
    bool                 musicLoaded = false;

    float charge;
    float score;
    float spawnTimer;
    float orbTimer;
    float laserTimer;
    float halfLaserTimer;
    float difficultyFactor;
    bool  isChoosing;          // true while at least one upgrade is waiting to be picked
    bool  isDead;
    bool  isPaused = false;
    bool  isMuted = false;
    int   forcedPhase = -1;   // >= 0: the run only ever uses this PhaseType (the menu only offers playable phases)

    // ── Seeded runs: the seed decides the phase order and the upgrade offers ───
    std::uint32_t seed = 1;              // set before reset(); same seed = same phases + same first offers
    std::string   seedCode() const;      // short hex code shown on the results screen

    // ── Run options (set from the menu before reset()) ─────────────────────────
    bool classic = false;    // no abilities or upgrades at all; orbs are a different colour and heal a little
    bool pacifist = false;   // no health: you are invincible and a hit counter replaces the HP bar
    int  hitCount() const;   // pacifist: how many times you were hit
    float deathTime() const; // seconds since you died (0 while alive)

    // ── Attract mode: the game plays itself (invincible, silent) behind the menu ─
    bool attract = false;
    void startAttract();

    // ── Death sequence: freeze -> flash + pixel shatter -> results ─────────────
    bool resultsReady() const;           // true once the results screen is fully shown

    // ── Pre-game draft: pick 1 active ability, then 2 of 6 random upgrades ────
    bool isDrafting = false;
    std::array<UpgradeID, 6> draftChoices{};
    std::array<bool, 6>      draftTaken{};
    int  draftPicksLeft = 0;
    std::array<sf::FloatRect, 8> getDraftCardRects() const;
    int  draftStage = 0;                       // 0: pick ONE active ability, 1: pick 2 of 6 random upgrades
    int  draftCardCount() const { return draftStage == 0 ? 8 : 6; }
    int  phaseIndex() const { return static_cast<int>(currentPhase); }
    std::string upgradeSummary() const;        // "id:level,..." for the leaderboard
    void handleDraft(int opt);   // opt = 1..8

    // ── Level-ups ─────────────────────────────────────────────────────────────
    // Upgrades are picked ONLY on the full-screen upgrade screen ([U] key or the
    // badge in the top-right corner). The old quick-pick cards on the right are gone.
    int pendingUpgradeCount = 0;              // upgrades earned but not yet picked - stacks
    void gainUpgradesFromCharge();            // drains charge into pendingUpgradeCount
    // Only [4] is used now: the always-visible "[U] upgrades" badge (top right).
    // [0]-[3] are empty (zero-size) rects, kept so the array size stays the same.
    std::array<sf::FloatRect, 5> getChoiceCardRects() const;
    void toggleUpgradeScreen();
    void upgradeScreenMove(int dx, int dy);
    void upgradeScreenPick();
    void upgradeScreenClick(sf::Vector2f p);
    std::vector<UpgradeID>    upgradeScreenItems() const;
    std::vector<sf::FloatRect> getUpgradeScreenRects() const;
    int  upgradeScreenNewCount() const;  // layout, shared by draw() and click hit-testing

    float shrinkEventTimer;
    float shrinkTelegraph;
    float shrinkActive;
    bool  isShrunk;

    float shakeTimer;
    float shakeIntensity;

    // ── Phase state ───────────────────────────────────────────────────────────
    PhaseType currentPhase;
    float     phaseTimer;
    bool      phaseChanging;
    float     phaseTransition;
    float     phaseNameTimer;
    float     phaseFlash;

    // ── Upgrade state ─────────────────────────────────────────────────────────
    std::array<int, UPGRADE_COUNT>  upgradeCounts{};
    std::array<UpgradeID, 6>        currentChoices{};   // 0-4: random options (new upgrades or ones you own), 5: the permanent regen option
    int  newCount = 5;                                   // how many of cards 0-4 are valid
    bool isUpgradeScreen = false;                        // the opaque full-screen upgrade menu is open
    int  upgradeCursor = 0;                              // selected item on that screen

    sf::Vector2f phaseStepGhost;
    sf::Vector2f phaseStepGhostVel;

    bool  shieldActive = false;
    float shieldRecharge = 0.f;

    bool  bulletTimeActive = false;
    float bulletTimeTimer = 0.f;
    float bulletTimeCooldown = 0.f;

    float phaseSightTimer = 0.f;

    bool         dodgeActive = false;
    float        dodgeTimer = 0.f;
    float        dodgeCooldown = 0.f;
    sf::Vector2f dodgeVel{};

    float regenTimer = 0.f;
    float phaseStepCooldown = 0.f;
    float momentumSpeed = 0.f;       // (old speed-bonus Momentum, unused)
    float momentumStopTimer = 0.f;   // (old speed-bonus Momentum, unused)
    int   momentumStacks = 0;        // Momentum: the current combo
    float momentumTimer = 0.f;       // Momentum: seconds toward the next combo step
    float burstCd = 0.f;             // Burst: seconds until it can fire again
    float stimTimer = 0.f;           // Stim: seconds of speed left
    float stimCd = 0.f;              // Stim: seconds until it can be used again

    bool lastStandUsed = false;
    bool sacrificeArmed = false;

    Game();
    void reset();
    void update(float dt);
    void draw(sf::RenderWindow& win, sf::View gameView);
    // Picks an upgrade directly by slot (1-4). No longer bound to keys or clicks - the
    // upgrade screen uses upgradeScreenPick(). Opt 5 opens the upgrade screen.
    void handleChoice(int opt);

private:
    void getDiff(float& spd, int& bDmg, int& lDmg) const;

    void spawnPattern();
    void spawnSingleLaser();
    void spawnLaserSeries();
    void spawnHalfLaser();
    void spawnCrossLaser();
    void spawnRotatingLaser();
    void spawnMines();
    void spawnSlowZone();
    void spawnBoxSplit();
    void spawnAimedLaser();
    void orbBurst(int lvl);   // BURST upgrade: tiny clear around the player
    sf::Color phaseShade(sf::Color base) const;   // base attack colour -> shade of the phase colour

    float crossLaserTimer = 0.f;
    float rotatingLaserTimer = 0.f;

    void addWarning(int side, float centre, float span, sf::Color col, float dur);
    void addShake(float intensity, float duration);

    void        pickNewPhase();
    sf::Color   phaseColor()  const;
    const char* phaseName()   const;

    void buildChoices();
    void resolveChoice(UpgradeID id);
    void applyUpgrade(UpgradeID id);
    void pickUpgrade(UpgradeID id);   // applies a chosen upgrade (handles Power Draw)
    bool upgradeAvailable(UpgradeID id) const;

    static sf::Vector2f nrm(sf::Vector2f d);
};