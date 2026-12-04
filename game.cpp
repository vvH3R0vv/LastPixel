// game.cpp - the Game core: construction, reset, seeds, attract mode and the per-frame update
#include "game_internal.h"

static void resetRunStats() {
    gRunTime = 0.f; gGrazeCd = 0.f; gGrazes = 0; gOrbsCollected = 0;
    gClearCd = 0.f; gClearFlash = 0.f; gKiller = "UNKNOWN";
    gScoreTier = 0; gScorePulse = 0.f;
    gMirrorTimer = 0.f; gMirrorCd = 0.f; gMirrorSfxCd = 0.f; gPowerArmed = false; gWasPanic = false;
    gHurtPending = false; gShieldPenalized = false; gRegenHit = false;
    gSplitTele = 0.f; gSplitTimer = 0.f; gDotCd = 0.f;
    gVanishTimer = 0.f; gVanishCd = 0.f; gStepPlaced = false; gStepKeyWas = false; gBursts.clear();
    gInvisTimer = 0.f; gInvisCd = 6.f; gTimeBuffer = 0.f; gAdaptiveUsed = false;
    gHitGlow = 0.f; gLuckyFlash = 0.f; gLastFrameSlow = false; gPanicActive = false; gBigOrbSpawned = false;
    gCrushCd = 0.f; gDeadTimer = 0.f;
    gPendingSeen = 0; gPendingDelta = 0; gPendingPop = 0.f;
    gGrazeHeals = 0; gMusicVol = 100.f; gMusicPitch = 1.f; gScoreSweep = 0.f; gChargePulse = 0.f;
    gPhaseArrive = 0.f; gLastPhaseI = -1; gOrbParts.clear(); gOrbRings.clear(); gTrail.clear();
    gDeathT = 0.f; gShardsSpawned = false; gShards.clear();
    gAbsorbArmed = false; gAbsorbCd = 0.f; gAbsorbFlash = 0.f; gHitCount = 0;
    for (auto& c : gEventCount) c = 0;   // spawn-event counters restart with every run
    gScoreShown = 0.f; gMilestoneBanner = 0.f; gMilestoneValue = 0;
}

static std::string attackName(const Attack& a) {
    if (a.isHoming)   return "HOMING SHOT";
    if (a.isSplitter) return "SPLITTER";
    if (a.isRicochet) return "RICOCHET";
    if (a.accel > 0.f) return "ACCEL FAN";
    if (a.accel < 0.f) return "SLOWING RING";
    if (a.activeColor.r == 255 && a.activeColor.g == 140 && a.activeColor.b == 30)
        return "SPLIT SHARD";
    return "BULLET";
}
static std::string laserName(const Laser& l) {
    if (l.isRotating) return "SPIN LASER";
    if (l.isSlab)     return "LASER SLAB";
    return "LASER";
}

// ── Helpers ───────────────────────────────────────────────────────────────────

sf::Vector2f Game::nrm(sf::Vector2f d) {
    float l = std::sqrt(d.x * d.x + d.y * d.y);
    return l > 0.f ? d / l : sf::Vector2f(0.f, 0.f);
}

void Game::addShake(float intensity, float duration) {
    shakeIntensity = intensity;
    shakeTimer = duration;
}

void Game::getDiff(float& spd, int& bDmg, int& lDmg) const {
    float raw = 175.f * (0.8f + difficultyFactor * 0.2f);   // same start speed, ~1/3 slower growth
    float excess = std::max(0.f, raw - MAX_SPD);
    spd = std::min(raw, MAX_SPD);                           // speed is capped
    bDmg = std::min(2 + (int)(excess / 36.f), MAX_BULLET_DMG); // damage caps out
    lDmg = bDmg;                                            // lasers hit for normal damage
}

// ── Seeds, attract mode, death sequence ───────────────────────────────────────

std::string Game::seedCode() const {
    char b[16];
    std::snprintf(b, sizeof b, "%06X", static_cast<unsigned>(seed & 0xFFFFFFu));
    return b;
}

int Game::hitCount() const { return gHitCount; }
float Game::deathTime() const { return isDead ? gDeathT : 0.f; }

bool Game::resultsReady() const { return isDead && gDeathT >= DEATH_RESULTS_AT + DEATH_RESULTS_FADE; }

// The demo run behind the menu: invincible, silent, picks its own upgrades, loops forever.
void Game::startAttract() {
    gAttractMute = true;                // picking the demo's upgrades must stay silent
    attract = true;
    classic = false; pacifist = false;  // the demo always shows the full game
    forcedPhase = -1;
    seed = ui::randomSeed();
    reset();
    isDrafting = false;                 // no draft: the demo just plays
    pickUpgrade(UpgradeID::SHIELD);
    pickUpgrade(UpgradeID::HP_REGEN);
}

// ── Constructor / reset ───────────────────────────────────────────────────────

Game::Game()
    : fontLoaded(false)
    , charge(0.f), score(0.f)
    , spawnTimer(0.f), orbTimer(0.f)
    , laserTimer(8.f), halfLaserTimer(22.f)
    , difficultyFactor(1.f)
    , isChoosing(false), isDead(false)
    , shrinkEventTimer(18.f), shrinkTelegraph(0.f), shrinkActive(0.f), isShrunk(false)
    , shakeTimer(0.f), shakeIntensity(0.f)
    , currentPhase(static_cast<PhaseType>(rand() % 10))
    , phaseTimer(15.f + static_cast<float>(rand() % 6))
    , phaseChanging(false), phaseTransition(0.f)
    , phaseNameTimer(1.8f), phaseFlash(0.f)
{
    if (assets::openFont(font, assets::RES_FONT, "Nasa.ttf")) fontLoaded = true;
    sfxInit();
    box = NORMAL_BOX;

    if (assets::openMusic(music, assets::RES_MUSIC, "try.ogg")) {
        musicLoaded = true;
        music.setLooping(true);
        music.setPitch(0.5f);
        music.setVolume(100);
        music.play();
    }
}

void Game::reset() {
    gPhaseRng.seed(seed);                      // the run seed decides the phase order...
    gDropRng.seed(seed ^ 0x9E3779B9u);         // ...and, separately, the upgrade offers
    player = Player();
    attacks.clear(); lasers.clear(); orbs.clear(); warnings.clear(); pathTeles.clear();
    mines.clear(); slowZones.clear();
    box = NORMAL_BOX;
    charge = 0.f; score = 0.f;
    spawnTimer = 0.f; orbTimer = 0.f; shakeTimer = 0.f;
    laserTimer = 8.f; halfLaserTimer = 22.f;
    crossLaserTimer = 0.f; rotatingLaserTimer = 0.f;
    difficultyFactor = 1.f;
    isDead = false; isChoosing = false;
    pendingUpgradeCount = 0;
    shrinkEventTimer = 18.f; shrinkTelegraph = 0.f; shrinkActive = 0.f;
    isShrunk = false;
    currentPhase = forcedPhase >= 0 ? static_cast<PhaseType>(forcedPhase)
        : static_cast<PhaseType>(phaseRand(10));
    phaseTimer = 15.f + static_cast<float>(phaseRand(6));
    phaseChanging = false;
    phaseTransition = 0.f;
    phaseNameTimer = 1.8f;
    phaseFlash = 0.f;

    upgradeCounts.fill(0);
    sacrificeArmed = false;
    shieldActive = false;
    shieldRecharge = 0.f;
    phaseSightTimer = 0.f;
    dodgeActive = false;
    dodgeTimer = 0.f;
    dodgeCooldown = 0.f;
    dodgeVel = {};
    regenTimer = 0.f;
    phaseStepCooldown = 0.f;
    phaseStepGhost = sf::Vector2f(
        NORMAL_BOX.position.x + NORMAL_BOX.size.x * 0.5f,
        NORMAL_BOX.position.y + NORMAL_BOX.size.y * 0.5f);
    {
        float angle = static_cast<float>(rand() % 628) / 100.f;
        phaseStepGhostVel = sf::Vector2f(std::cos(angle), std::sin(angle)) * 90.f;
    }
    momentumSpeed = 0.f;
    momentumStopTimer = 0.f;
    momentumStacks = 0; momentumTimer = 0.f; burstCd = 0.f; stimTimer = 0.f; stimCd = 0.f;
    lastStandUsed = false;
    bulletTimeActive = false;
    bulletTimeTimer = 0.f;
    bulletTimeCooldown = 0.f;
    resetRunStats();

    if (musicLoaded) {
        music.stop();            // music starts when the draft finishes
        music.setPitch(0.5f);
    }

    // ── Pre-game: first pick ONE active ability, then 2 of 6 random upgrades ───────
    draftStage = 0;
    draftTaken.fill(false);
    draftPicksLeft = 1;
    isDrafting = !classic;   // classic has no draft: straight into the run
    if (classic && musicLoaded && !attract) music.play();
    if (pacifist) { player.maxHp = PACIFIST_HP; player.hp = PACIFIST_HP; }

    dotZones.clear();
    if (currentPhase == PhaseType::ECHO) {   // ECHO runs in the small arena
        box = SHRUNK_BOX; isShrunk = true; shrinkActive = 1e9f;
    }
}

// BLIGHT: is there a 64x64 pocket (plus a 13px margin) that no toxic zone touches?
static bool findDeadSpace(const sf::FloatRect& box, const std::vector<DotZone>& zones, sf::Vector2f& out) {
    const float S = 64.f, GAP = 13.f;
    std::vector<sf::Vector2f> cands;
    for (float y = box.position.y; y + S <= box.position.y + box.size.y + 0.1f; y += 12.f)
        for (float x = box.position.x; x + S <= box.position.x + box.size.x + 0.1f; x += 12.f) {
            sf::FloatRect r(sf::Vector2f(x - GAP, y - GAP), sf::Vector2f(S + GAP * 2.f, S + GAP * 2.f));
            bool hit = false;
            for (const auto& z : zones)
                if (!z.isDead() && z.shape.getGlobalBounds().findIntersection(r)) { hit = true; break; }
            if (!hit) cands.push_back(sf::Vector2f(x, y));
        }
    if (cands.empty()) return false;
    out = cands[prand() % cands.size()];
    return true;
}

// ── Update ────────────────────────────────────────────────────────────────────

void Game::update(float dt) {
    gSfxMuted = isMuted;   // M also mutes the menu sounds
    gAttractMute = attract;
    if (pendingUpgradeCount != gPendingSeen) {   // badge pop: count went up / down
        gPendingDelta = pendingUpgradeCount - gPendingSeen;
        gPendingSeen = pendingUpgradeCount;
        gPendingPop = 1.f;
    }
    if (isDead && !attract) {   // death sequence: freeze -> flash + pixel shatter -> results
        gDeathT += dt;
        if (!gShardsSpawned && gDeathT >= DEATH_FREEZE) {
            gShardsSpawned = true;
            const sf::Vector2f psz = player.shape.getSize(), p0 = player.shape.getPosition(), pc = player.getCenter();
            for (int gy = 0; gy < DEATH_SHARD_GRID; ++gy)
                for (int gx = 0; gx < DEATH_SHARD_GRID; ++gx) {
                    sf::Vector2f c = p0 + sf::Vector2f((gx + 0.5f) * psz.x / DEATH_SHARD_GRID, (gy + 0.5f) * psz.y / DEATH_SHARD_GRID);
                    sf::Vector2f d = c - pc;
                    float l = std::sqrt(d.x * d.x + d.y * d.y);
                    if (l < 0.1f) { float a = static_cast<float>(rand() % 628) / 100.f; d = sf::Vector2f(std::cos(a), std::sin(a)); l = 1.f; }
                    d /= l;
                    float sp = 35.f + static_cast<float>(rand() % 110);
                    float life = DEATH_SHARD_LIFE * (0.6f + static_cast<float>(rand() % 40) / 100.f);
                    gShards.push_back({ c, d * sp, life, life });
                }
        }
        for (auto& s : gShards) { s.t -= dt; s.pos += s.vel * dt; s.vel *= (1.f - std::min(1.f, dt * 1.6f)); }
        gShards.erase(std::remove_if(gShards.begin(), gShards.end(), [](OrbPart& s) { return s.t <= 0.f; }), gShards.end());
    }
    if (musicLoaded && !attract) {   // upgrade screen: a lot quieter and at the slow 1x speed (eased, not snapped)
        const float volTarget = isUpgradeScreen ? 30.f : 100.f;
        gMusicVol += std::clamp(volTarget - gMusicVol, -dt * 220.f, dt * 220.f);
        music.setVolume(isMuted ? 0.f : gMusicVol);
        if (isUpgradeScreen) {
            gMusicPitch += std::clamp(1.f - gMusicPitch, -dt * 1.5f, dt * 1.5f);
            music.setPitch(gMusicPitch);
        }
    }
    if (isDead || isPaused || isDrafting || isUpgradeScreen) return;
    if (attract) {                       // demo run: invincible, picks upgrades itself, restarts every ~70 s
        player.hp = player.maxHp;
        player.invTime = 1.f;
        orbs.clear(); gOrbParts.clear(); gOrbRings.clear();   // the demo shows no orbs
        if (gRunTime > ATTRACT_LOOP_SECONDS) { startAttract(); return; }
        if (isChoosing && pendingUpgradeCount > 0) handleChoice(1);
    }
    if (gPendingPop > 0.f) gPendingPop = std::max(0.f, gPendingPop - dt / 0.9f);
    if (gChargePulse > 0.f) gChargePulse = std::max(0.f, gChargePulse - dt * 3.f);
    if (static_cast<int>(currentPhase) != gLastPhaseI) { gLastPhaseI = static_cast<int>(currentPhase); gPhaseArrive = 1.f; }
    if (gPhaseArrive > 0.f) gPhaseArrive = std::max(0.f, gPhaseArrive - dt / 1.1f);
    for (auto& p : gOrbParts) { p.t -= dt; p.pos += p.vel * dt; p.vel *= (1.f - std::min(1.f, dt * 3.f)); }
    for (auto& p : gOrbRings) p.t -= dt;
    gOrbRings.erase(std::remove_if(gOrbRings.begin(), gOrbRings.end(), [](OrbPart& p) { return p.t <= 0.f; }), gOrbRings.end());
    gOrbParts.erase(std::remove_if(gOrbParts.begin(), gOrbParts.end(), [](OrbPart& p) { return p.t <= 0.f; }), gOrbParts.end());

    {   // Time Buffer (after a hit) and Last Frame (one hit from death) slow the game a little
        float timeScale2 = 1.f;
        gLastFrameSlow = false;
        if (gTimeBuffer > 0.f) { gTimeBuffer -= dt; timeScale2 *= BUFFER_SCALE; }
        int lfLvl = upgradeCounts[static_cast<int>(UpgradeID::LAST_FRAME)];
        if (lfLvl > 0 && player.hp > 0) {
            float ts; int bd, ld;
            getDiff(ts, bd, ld);
            int threat = bd + (upgradeCounts[static_cast<int>(UpgradeID::BULWARK)] > 0 ? 1 : 0);
            if (player.hp <= threat) { timeScale2 *= LASTFRAME_SCALE[std::min(lfLvl - 1, 2)]; gLastFrameSlow = true; }
        }
        dt *= timeScale2;
    }

    score += dt * 10.f;
    gRunTime += dt;
    {   // score milestone pulse: small every 100, big every 1000
        int tier = static_cast<int>(score / 100.f);
        if (tier > gScoreTier) {
            gScoreTier = tier; gScorePulse = (tier % 10 == 0) ? 1.f : 0.6f; gScoreSweep = 1.f;
            if (tier % SCORE_BANNER_EVERY == 0) { gMilestoneBanner = SCORE_BANNER_TIME; gMilestoneValue = tier * 100; }
        }
        gScoreShown += (score - gScoreShown) * std::min(1.f, dt * 14.f);
        if (gMilestoneBanner > 0.f) gMilestoneBanner = std::max(0.f, gMilestoneBanner - dt);
        if (gScorePulse > 0.f) gScorePulse = std::max(0.f, gScorePulse - dt * 1.6f);
        if (gScoreSweep > 0.f) gScoreSweep = std::max(0.f, gScoreSweep - dt * 2.f);
    }
    if (gGrazeCd > 0.f) gGrazeCd -= dt;
    difficultyFactor += 0.03f * dt;
    phaseFlash += dt;

    // ── Phase transition: only stops NEW attacks from spawning ────────────────
    // Everything else (movement, abilities, orbs, existing attacks) keeps running.
    if (phaseChanging) {
        phaseTransition -= dt;
        if (phaseTransition <= 0.f) {
            phaseChanging = false;
            pickNewPhase();
        }
    }

    // ── Phase countdown ───────────────────────────────────────────────────────
    if (!phaseChanging) {
        phaseTimer -= dt;
        if (phaseTimer <= 0.f) {
            phaseChanging = true;
            phaseTransition = PHASE_TRANSITION_LEN;
            phaseFlash = 0.f;
        }
    }
    if (phaseNameTimer > 0.f) phaseNameTimer -= dt;

    // ── Phase Sight ───────────────────────────────────────────────────────────
    {
        // The window ends when the NEW phase begins, so the 2 s transition counts toward it.
        int psLvl = upgradeCounts[static_cast<int>(UpgradeID::PHASE_SIGHT)];
        float untilNewPhase = phaseChanging ? phaseTransition : phaseTimer + PHASE_TRANSITION_LEN;
        phaseSightTimer = (psLvl > 0 && untilNewPhase <= PS_DURATIONS[std::min(psLvl - 1, 2)])
            ? untilNewPhase : 0.f;
    }

    // ── Shield recharge ───────────────────────────────────────────────────────
    int shieldLevel = upgradeCounts[static_cast<int>(UpgradeID::SHIELD)];
    if (shieldLevel > 0 && !shieldActive && shieldRecharge <= 0.f) {
        shieldRecharge = SHIELD_START_RECHARGE[std::min(shieldLevel - 1, 2)];
        gShieldPenalized = true;   // already the long timing
    }
    if (shieldRecharge > 0.f) {
        // Hurt while recharging: stretch the recharge from the short to the long time
        if (gHurtPending && !gShieldPenalized && shieldLevel > 0) {
            int li = std::min(shieldLevel - 1, 2);
            shieldRecharge += SHIELD_LONG[li] - SHIELD_SHORT[li];
            gShieldPenalized = true;
        }
        shieldRecharge -= dt;
        if (shieldRecharge <= 0.f) shieldActive = true;
    }

    // ── HP Regen ──────────────────────────────────────────────────────────────
    int regenLevel = upgradeCounts[static_cast<int>(UpgradeID::HP_REGEN)];
    float regenInterval = regenLevel > 0
        ? REGEN_INTERVALS[std::min(regenLevel - 1, 2)]
        : REGEN_BASE_INTERVAL;
    regenTimer += (currentPhase == PhaseType::BLIGHT) ? 0.f : dt;   // BLIGHT: passive regen disabled
    if (gHurtPending) gRegenHit = true;
    // Hurt during this interval -> it takes longer; unhurt the whole time -> normal timing
    if (regenTimer >= (gRegenHit ? regenInterval * REGEN_SLOW_MUL : regenInterval)) {
        regenTimer = 0.f;
        gRegenHit = false;
        if (player.hp < player.maxHp) { player.hp++; sfx(SND_REGEN, 35.f); }
    }
    gHurtPending = false;   // shield + regen have both looked at it now

    // ── Panic: at 1 HP every active ability fires on its own ─────────────────
    float pnS; int pnB, pnL;
    getDiff(pnS, pnB, pnL);
    const bool panic = upgradeCounts[static_cast<int>(UpgradeID::PANIC)] > 0 && player.hp > 0 &&
        player.hp <= pnB + (upgradeCounts[static_cast<int>(UpgradeID::BULWARK)] > 0 ? 1 : 0);   // one hit from death
    gPanicActive = panic;
    if (panic && !gWasPanic) sfx(SND_PANIC, 100.f);
    gWasPanic = panic;

    // ── Vanish (X): hidden and untouchable for a moment, back in the same place ──
    int vanishLvl = upgradeCounts[static_cast<int>(UpgradeID::VANISH)];
    if (gVanishCd > 0.f)    gVanishCd -= dt;
    if (gVanishTimer > 0.f) gVanishTimer -= dt;
    if (vanishLvl > 0 && gVanishTimer <= 0.f && gVanishCd <= 0.f &&
        (keys::down(Act::ACTIVE) || panic)) {
        gVanishTimer = VANISH_DUR[std::min(vanishLvl - 1, 2)];
        gVanishCd = VANISH_CDS[std::min(vanishLvl - 1, 2)];
        gVanishPos = player.shape.getPosition();
        sfx(SND_VANISH, 90.f);
    }
    const bool vanished = gVanishTimer > 0.f;

    // ── Dodge Roll ────────────────────────────────────────────────────────────
    int dodgeLevel = upgradeCounts[static_cast<int>(UpgradeID::DODGE_ROLL)];
    if (dodgeCooldown > 0.f) dodgeCooldown -= dt;
    if (dodgeActive) {
        dodgeTimer -= dt;
        player.shape.move(dodgeVel * dt);
        if (dodgeTimer <= 0.f) dodgeActive = false;
    }
    if (dodgeLevel > 0 && !dodgeActive && !vanished) {
        if ((keys::down(Act::ACTIVE) || panic) && dodgeCooldown <= 0.f) {
            sf::Vector2f dir(0.f, 0.f);
            if (keys::down(Act::MOVE_LEFT))  dir.x -= 1.5f;
            if (keys::down(Act::MOVE_RIGHT)) dir.x += 1.5f;
            if (keys::down(Act::MOVE_UP))    dir.y -= 1.5f;
            if (keys::down(Act::MOVE_DOWN))  dir.y += 1.5f;
            if (dir.x == 0.f && dir.y == 0.f && panic)   // panic roll with no input: head for the middle
                dir = sf::Vector2f(box.position.x + box.size.x * 0.5f, box.position.y + box.size.y * 0.5f) - player.getCenter();
            if (dir.x == 0.f && dir.y == 0.f) dir.x = 1.f;
            dodgeVel = nrm(dir) * DODGE_SPEED;
            dodgeTimer = DODGE_TIME;
            dodgeActive = true; sfx(SND_ROLL, 90.f);
            dodgeCooldown = DODGE_COOLS[std::min(dodgeLevel - 1, 2)];
        }
    }

    // ── Phase Step (Q): 1st press marks a ghost where you stand (no cooldown),
    //    2nd press teleports you back to it (then the cooldown starts) ──────────
    int psLevel = upgradeCounts[static_cast<int>(UpgradeID::PHASE_STEP)];
    if (phaseStepCooldown > 0.f) phaseStepCooldown -= dt;
    bool stepKey = keys::down(Act::ACTIVE);
    bool stepEdge = stepKey && !gStepKeyWas;
    gStepKeyWas = stepKey;
    if (psLevel > 0 && !vanished) {
        if (!gStepPlaced) {
            if (stepEdge) {
                phaseStepGhost = player.shape.getPosition();
                gStepPlaced = true;
                sfx(SND_STEP, 60.f);
            }
        }
        else if (phaseStepCooldown <= 0.f && (stepEdge || panic)) {
            sf::Vector2f g = phaseStepGhost;
            g.x = std::clamp(g.x, box.position.x, box.position.x + box.size.x - player.shape.getSize().x);
            g.y = std::clamp(g.y, box.position.y, box.position.y + box.size.y - player.shape.getSize().y);
            player.shape.setPosition(g);
            gStepPlaced = false;
            sfx(SND_STEP, 90.f);
            phaseStepCooldown = STEP_COOLS[std::min(psLevel - 1, 2)];
        }
    }

    // ── Bullet Time (R key) ───────────────────────────────────────────────────
    int btLevel = upgradeCounts[static_cast<int>(UpgradeID::BULLET_TIME)];
    if (bulletTimeCooldown > 0.f) bulletTimeCooldown -= dt;
    if (bulletTimeActive) {
        bulletTimeTimer -= dt;
        if (bulletTimeTimer <= 0.f) bulletTimeActive = false;
    }
    if (btLevel > 0 && !bulletTimeActive && bulletTimeCooldown <= 0.f) {
        if (keys::down(Act::ACTIVE) || panic) {
            bulletTimeActive = true; sfx(SND_BTIME, 90.f);
            bulletTimeTimer = BT_DURATIONS[std::min(btLevel - 1, 2)];
            bulletTimeCooldown = BT_COOLS[std::min(btLevel - 1, 2)];
        }
    }
    float timeScale = bulletTimeActive ? BULLET_TIME_SCALE : 1.0f;

    // ── Clear (C key): wipes every shot, mine, laser and warning ──────────────
    int clearLvl = upgradeCounts[static_cast<int>(UpgradeID::CLEAR)];
    if (gClearCd > 0.f)    gClearCd -= dt;
    if (gClearFlash > 0.f) gClearFlash -= dt;
    for (auto& b : gBursts) b.t -= dt;
    gBursts.erase(std::remove_if(gBursts.begin(), gBursts.end(),
        [](BurstFx& b) { return b.t <= 0.f; }), gBursts.end());
    if (clearLvl > 0 && gClearCd <= 0.f && (keys::down(Act::ACTIVE) || panic)) {
        attacks.clear(); mines.clear(); lasers.clear(); warnings.clear(); pathTeles.clear(); dotZones.clear();
        gClearCd = CLEAR_CDS[std::min(clearLvl - 1, 2)];
        gClearFlash = 0.5f;
        gClearOrigin = player.getCenter();
        addShake(6.f, 0.3f);
        sfx(SND_CLEAR, 100.f);
    }

    // ── Invisible: now and then you fade out and aimed shots miss badly ───────────
    {
        int invLvl = upgradeCounts[static_cast<int>(UpgradeID::INVISIBLE)];
        if (invLvl > 0) {
            if (gInvisTimer > 0.f) gInvisTimer -= dt;
            else {
                gInvisCd -= dt;
                if (gInvisCd <= 0.f) {
                    gInvisTimer = INVIS_DUR[std::min(invLvl - 1, 2)];
                    gInvisCd = INVIS_PERIOD[std::min(invLvl - 1, 2)];
                }
            }
        }
        else gInvisTimer = 0.f;
    }

    // ── Mirror (V key): shots that touch you are reflected for a short time ────
    int mirrorLvl = upgradeCounts[static_cast<int>(UpgradeID::MIRROR)];
    if (gMirrorCd > 0.f)    gMirrorCd -= dt;
    if (gMirrorTimer > 0.f) gMirrorTimer -= dt;
    if (gMirrorSfxCd > 0.f) gMirrorSfxCd -= dt;
    if (mirrorLvl > 0 && gMirrorTimer <= 0.f && gMirrorCd <= 0.f &&
        (keys::down(Act::ACTIVE) || panic)) {
        gMirrorTimer = MIRROR_DUR[std::min(mirrorLvl - 1, 2)];
        gMirrorCd = MIRROR_CDS[std::min(mirrorLvl - 1, 2)];
        sfx(SND_MIRROR, 90.f);
    }
    const bool mirrorActive = gMirrorTimer > 0.f;

    // ── Stim: heal now, move faster for a while, then pay some HP back ─────────
    const int stimLvl = upgradeCounts[static_cast<int>(UpgradeID::STIM)];
    if (stimCd > 0.f) stimCd -= dt;
    if (stimTimer > 0.f) {
        stimTimer -= dt;
        if (stimTimer <= 0.f) {                                     // the speed has worn off
            stimTimer = 0.f;
            player.hp = std::max(1, player.hp - STIM_COST);          // ...and you pay for it (never lethal)
            sfx(SND_SLOW, 70.f);
        }
    }
    if (stimLvl > 0 && stimTimer <= 0.f && stimCd <= 0.f && (keys::down(Act::ACTIVE) || panic)) {
        const int ti = std::min(stimLvl - 1, 2);
        stimTimer = STIM_DUR[ti];
        stimCd = STIM_CDS[ti];
        player.hp = std::min(player.maxHp, player.hp + STIM_HEAL);
        sfx(SND_REGEN, 100.f);
    }
    const float stimMul = (stimTimer > 0.f) ? STIM_SPEED[std::min(stimLvl - 1, 2)] : 1.f;

    // ── Absorb: the next hit inside a short window heals you instead ──────────
    int absorbLvl = upgradeCounts[static_cast<int>(UpgradeID::ABSORB)];
    if (gAbsorbCd > 0.f)    gAbsorbCd -= dt;      // the cooldown only runs after a hit was absorbed
    if (gAbsorbFlash > 0.f) gAbsorbFlash -= dt;
    if (absorbLvl > 0 && !gAbsorbArmed && gAbsorbCd <= 0.f &&
        (keys::down(Act::ACTIVE) || panic)) {
        gAbsorbArmed = true;   // stays armed until it has absorbed exactly one hit, like the shield
        sfx(SND_SHIELD, 70.f);
    }

    // ── Sacrifice (F key) ──────────────────────────────────────────────────────────────
    int sacIdx = static_cast<int>(UpgradeID::SACRIFICE);
    if (upgradeCounts[sacIdx] > 0 && player.maxHp > SACRIFICE_HP_COST) {
        if ((keys::down(Act::ACTIVE) || (panic && player.maxHp >= SACRIFICE_HP_COST * 2)) && !sacrificeArmed) {
            sacrificeArmed = true; sfx(SND_SACRIFICE, 90.f);
            player.maxHp -= SACRIFICE_HP_COST;
            player.hp = std::min(player.maxHp, player.hp + SACRIFICE_HEAL);
            charge += SAC_CHARGE[std::min(upgradeCounts[sacIdx] - 1, 2)];
            gainUpgradesFromCharge();
        }
    }
    if (!keys::down(Act::ACTIVE)) sacrificeArmed = false;

    // ── Momentum: a combo that grows while you stay unhurt and adds to orb charge ──
    // One step every MOMENTUM_STEP_TIME seconds without a hit, up to a cap per level. A hit resets it.
    const int momLevel = upgradeCounts[static_cast<int>(UpgradeID::MOMENTUM)];
    if (momLevel > 0) {
        const int maxStacks = static_cast<int>(MOMENTUM_MAX_STACKS[std::min(momLevel - 1, 2)]);
        if (momentumStacks < maxStacks) {
            momentumTimer += dt;
            if (momentumTimer >= MOMENTUM_STEP_TIME) { momentumTimer -= MOMENTUM_STEP_TIME; ++momentumStacks; }
        }
        else momentumTimer = 0.f;
    }

    // ── Orb settings ──────────────────────────────────────────────────────────
    int magnetLevel = upgradeCounts[static_cast<int>(UpgradeID::ORB_CHARGE)];
    float orbInterval = 4.f;                           // Orb Charge no longer slows orb spawns
    float orbCharge = ORB_CHARGE_BASE + ORB_CHARGE_STEP * magnetLevel;
    if (upgradeCounts[static_cast<int>(UpgradeID::GLASS)] > 0) orbCharge *= GLASS_ORB_MUL;   // Glass: orbs are worth double
    if (momentumStacks > 0) orbCharge *= 1.f + MOMENTUM_PER_STACK * momentumStacks;            // Momentum: the combo adds to every orb
    if (stimTimer > 0.f) orbCharge *= STIM_ORB_MUL;                                          // Stim: orbs are worth less while it lasts
    const int burstLvl = upgradeCounts[static_cast<int>(UpgradeID::BURST)];
    if (burstCd > 0.f) burstCd -= dt;

    // Bonus orb: when regular orbs end, ONE big yellow orb (3x lifetime) finishes the current upgrade
    if (!classic && !gBigOrbSpawned && score >= ORB_FADE_END) {
        gBigOrbSpawned = true;
        reseedEvent(seed, EV_BIG_ORB);
        Orb big(box.position.x + 40.f + static_cast<float>(prand() % std::max(1, static_cast<int>(box.size.x - 80.f))),
            box.position.y + 40.f + static_cast<float>(prand() % std::max(1, static_cast<int>(box.size.y - 80.f))));
        big.shape.setSize({ 16.f, 16.f });
        big.shape.setOutlineColor(pal::c(255, 255, 200));
        big.shape.setOutlineThickness(2.f);
        big.life = 18.f;
        orbs.push_back(big);
        sfx(SND_READY, 90.f);
    }

    // ── Slow zone speed penalty (Bulwark ignores it) ───────────────────────────
    const bool bulwark = upgradeCounts[static_cast<int>(UpgradeID::BULWARK)] > 0;
    float slowMul = 1.f;
    for (auto& sz : slowZones)
        if (!bulwark && !sz.isDead() && sz.isActive() && sz.contains(player.getBounds()))
        {
            slowMul = sz.slowFactor; break;
        }

    // ── Player movement ───────────────────────────────────────────────────────
    int hpPre = player.hp;
    float phaseSpeed = (currentPhase == PhaseType::BLITZ) ? 0.95f : 1.f;   // TEARS: a tiny bit slower
    if (gVanishTimer > 0.f) phaseSpeed *= VANISH_MOVE_MUL;                   // Vanish: extremely slow
    {   // Resilience (longer i-frames) and Dimensional (walls wrap)
        int resLvl = upgradeCounts[static_cast<int>(UpgradeID::RESILIENCE)];
        player.invDuration = resLvl > 0 ? RES_INV[std::min(resLvl - 1, 2)] : BASE_INVULN_TIME;
        player.wrap = upgradeCounts[static_cast<int>(UpgradeID::DIMENSIONAL)] > 0;
    }
    if (attract) {   // the demo "player": steers away from nearby shots and drifts toward the middle
        sf::Vector2f pc = player.getCenter();
        sf::Vector2f steer = (box.position + box.size * 0.5f - pc) * ATTRACT_CENTER_PULL;
        for (const auto& a : attacks) {
            if (!a.active) continue;
            sf::Vector2f d = pc - a.shape.getPosition();
            float d2 = d.x * d.x + d.y * d.y;
            if (d2 < ATTRACT_DODGE_RADIUS * ATTRACT_DODGE_RADIUS && d2 > 1.f) steer += d / d2 * ATTRACT_DODGE_PUSH;
        }
        steer += sf::Vector2f(std::sin(gRunTime * 0.7f), std::cos(gRunTime * 0.9f)) * 0.3f;
        float sl = std::sqrt(steer.x * steer.x + steer.y * steer.y);
        if (sl > 1.f) steer /= sl;
        player.shape.move(steer * ATTRACT_SPEED * slowMul * phaseSpeed * dt);
        sf::Vector2f p = player.shape.getPosition();
        p.x = std::clamp(p.x, box.position.x, box.position.x + box.size.x - player.shape.getSize().x);
        p.y = std::clamp(p.y, box.position.y, box.position.y + box.size.y - player.shape.getSize().y);
        player.shape.setPosition(p);
    }
    else player.update(dt, box, slowMul * stimMul * phaseSpeed);
    if (player.hp < hpPre) {
        gKiller = "THE WALL";
        if (upgradeCounts[static_cast<int>(UpgradeID::GLASS)] > 0) player.hp -= (hpPre - player.hp) * (GLASS_DMG_MUL - 1);   // Glass: wall touches hurt double too
    }
    if (player.tookDamage) {
        if (pacifist) ++gHitCount;   // pacifist: the hit counter replaces health
        addShake(4.f, 0.22f); player.tookDamage = false; gHurtPending = true; sfx(SND_HIT, 100.f);
        gHitGlow = 1.f;
        momentumStacks = 0; momentumTimer = 0.f;                       // Momentum: a hit breaks the combo
        if (burstLvl > 0 && burstCd <= 0.f) {                          // Burst: a shockwave when you are hit, then a cooldown
            orbBurst(burstLvl);
            burstCd = BURST_CDS[std::min(burstLvl - 1, 2)];
        }
        int tbLvl = upgradeCounts[static_cast<int>(UpgradeID::TIME_BUFFER)];
        if (tbLvl > 0) gTimeBuffer = BUFFER_DUR[std::min(tbLvl - 1, 2)];
    }
    if (shakeTimer > 0.f) shakeTimer -= dt;
    {   // Player trail: short fading afterimages, much longer while dodge-rolling
        for (auto& p : gTrail) p.t -= dt;
        gTrail.erase(std::remove_if(gTrail.begin(), gTrail.end(), [](TrailPt& p) { return p.t <= 0.f; }), gTrail.end());
        if (gVanishTimer <= 0.f) {
            sf::Vector2f tp = player.shape.getPosition();
            if (gTrail.empty() || std::abs(gTrail.back().pos.x - tp.x) + std::abs(gTrail.back().pos.y - tp.y) > 0.5f) {
                float life = dodgeActive ? 0.45f : 0.16f;
                gTrail.push_back({ tp, life, life });
            }
        }
    }

    // ── Bullet pattern spawning ───────────────────────────────────────────────
    if (!phaseChanging) spawnTimer += dt;   // no new attacks during a phase shift
    // Same curve as always down to 0.6s, then it eases smoothly into a floor of
    // MIN_SPAWN_GAP so it stays hard but humanly reactable.
    float rawRate = 1.8f - difficultyFactor * 0.15f;
    float rate = rawRate > 0.6f
        ? rawRate
        : MIN_SPAWN_GAP + (0.6f - MIN_SPAWN_GAP) * std::exp(-(0.6f - rawRate) / (0.6f - MIN_SPAWN_GAP));
    if (currentPhase == PhaseType::BLITZ)    rate *= 1.f;
    if (currentPhase == PhaseType::LASER)    rate *= 1.f;
    if (currentPhase == PhaseType::HUNT)     rate *= 0.75f;
    if (currentPhase == PhaseType::SIEGE)    rate *= 1.f;
    if (currentPhase == PhaseType::FRACTURE) rate *= 1.25f;
    if (currentPhase == PhaseType::VOID)     rate *= 1.f;
    if (currentPhase == PhaseType::BLIGHT)   rate *= 1.1f;
    if (currentPhase == PhaseType::ECHO)     rate *= 0.45f;   // many more shots
    if (gSendCd > 0.f) gSendCd -= dt;
    if (spawnTimer > rate) {
        spawnTimer = 0.f;
        std::size_t before = attacks.size();
        reseedEvent(seed, EV_PATTERN);   // the Nth pattern is the same on every run of this seed
        spawnPattern();
        if (attacks.size() > before && gSendCd <= 0.f) { sfx(SND_SEND, 22.f); gSendCd = 0.12f; }   // subtle
    }

    // ── Laser spawning ────────────────────────────────
    if (currentPhase == PhaseType::SIEGE && !phaseChanging) {
        laserTimer -= dt;
        if (laserTimer <= 0.f) {
            laserTimer = std::max(5.f, 11.f - difficultyFactor * 0.4f);
            reseedEvent(seed, EV_LASER);
            (prand() % 2 == 0) ? spawnSingleLaser() : spawnLaserSeries();
        }

        crossLaserTimer -= dt;
        if (crossLaserTimer <= 0.f) {
            crossLaserTimer = std::max(8.f, 16.f - difficultyFactor * 0.4f);
            reseedEvent(seed, EV_CROSS_LASER);
            spawnCrossLaser();
        }
    }

    for (auto& l : lasers)
        if (!l.tinted) l.setTint(phaseShade(pal::c(COL_LASER)));

    // ── Box-shrink event ──────────────────────────────────────────────────────
    bool shrinkAllowed = (currentPhase == PhaseType::LASER ||
        currentPhase == PhaseType::SIEGE);
    float shrinkBaseTime = (currentPhase == PhaseType::LASER) ? 14.f : 18.f;

    if (shrinkAllowed && !phaseChanging && !isShrunk && shrinkTelegraph <= 0.f && gSplitTele <= 0.f && gSplitTimer <= 0.f) {
        shrinkEventTimer -= dt;
        if (shrinkEventTimer <= 0.f) { shrinkTelegraph = 1.8f; sfx(SND_SHRINK, 70.f); }
    }
    if (shrinkTelegraph > 0.f) {
        shrinkTelegraph -= dt;
        if (shrinkTelegraph <= 0.f) {
            box = SHRUNK_BOX; isShrunk = true; shrinkActive = 5.f;
            addShake(5.f, 0.35f);
            shrinkEventTimer = std::max(shrinkBaseTime, 28.f - difficultyFactor * 1.5f);
        }
    }
    if (isShrunk) {
        shrinkActive -= dt;
        if (shrinkActive <= 0.f) { box = NORMAL_BOX; isShrunk = false; addShake(3.f, 0.2f); }
    }

    // ── Box split: wall closes after the warning, opens again after a few seconds ──
    if (gSplitTele > 0.f) {
        gSplitTele -= dt;
        if (gSplitTele <= 0.f) {
            sf::Vector2f c = player.getCenter();
            const sf::FloatRect full = NORMAL_BOX;
            if (gSplitVertical) {
                float mid = full.position.x + full.size.x * 0.5f;
                bool right = c.x > mid;
                box = sf::FloatRect(sf::Vector2f(right ? mid : full.position.x, full.position.y),
                    sf::Vector2f(full.size.x * 0.5f, full.size.y));
            }
            else {
                float mid = full.position.y + full.size.y * 0.5f;
                bool bottom = c.y > mid;
                box = sf::FloatRect(sf::Vector2f(full.position.x, bottom ? mid : full.position.y),
                    sf::Vector2f(full.size.x, full.size.y * 0.5f));
            }
            gSplitTimer = 5.f;
            addShake(5.f, 0.35f);
        }
    }
    if (gSplitTimer > 0.f) {
        gSplitTimer -= dt;
        if (gSplitTimer <= 0.f) { box = NORMAL_BOX; addShake(3.f, 0.2f); }
    }

    // ── Orbs ──────────────────────────────────────────────────────────────────
    // Orbs get rarer and rarer after ORB_FADE_START and stop completely at ORB_FADE_END
    float orbFade = std::clamp((score - ORB_FADE_START) / (ORB_FADE_END - ORB_FADE_START), 0.f, 1.f);
    if (classic) orbFade = std::min(orbFade, CLASSIC_ORB_FADE_CAP);   // classic orbs heal, so they never dry up
    orbTimer += dt;
    if (orbFade < 1.f && orbTimer > orbInterval / (1.f - orbFade)) {
        orbTimer = 0.f;
        reseedEvent(seed, EV_ORB);   // the Nth orb (and its scatter minis) land in the same places on every run of this seed
        const int scatterLvl = upgradeCounts[static_cast<int>(UpgradeID::SCATTER)];
        if (scatterLvl > 0) {   // Scatter: the orb spawns as 3 smaller orbs, each in its own spot
            for (int i = 0; i < SCATTER_ORBS; ++i) {
                Orb part(
                    box.position.x + 20.f + prand() % (int)(box.size.x - 40),
                    box.position.y + 20.f + prand() % (int)(box.size.y - 40));
                part.shape.setSize({ SCATTER_ORB_SIZE, SCATTER_ORB_SIZE });
                orbs.push_back(part);
            }
        }
        else {
            orbs.push_back(Orb(
                box.position.x + 20.f + prand() % (int)(box.size.x - 40),
                box.position.y + 20.f + prand() % (int)(box.size.y - 40)));
            if (classic) orbs.back().shape.setFillColor(CLASSIC_ORB_COL);   // classic: healing orbs look different
        }

        sfx(SND_ORB_SPAWN, 25.f);
    }

    sf::Vector2f pp = player.getCenter();

    // Orb Magnet: orbs slowly drift toward the player
    int pullLvl = upgradeCounts[static_cast<int>(UpgradeID::ORB_MAGNET)];

    orbs.erase(std::remove_if(orbs.begin(), orbs.end(), [&](Orb& o) {
        o.update(dt);
        float osz = o.shape.getSize().x;
        if (upgradeCounts[static_cast<int>(UpgradeID::SCAVENGER)] > 0 && o.life <= 0.f && osz < 14.f) {
            if (osz > 11.f) {                          // Scavenger: a normal orb shrinks instead of vanishing
                sf::Vector2f mid = o.shape.getPosition() + o.shape.getSize() * 0.5f;
                o.shape.setSize({ 9.f, 9.f });
                o.shape.setPosition(mid - sf::Vector2f(4.5f, 4.5f));
            }
            else if (osz > 7.5f) {                     // a Scatter orb shrinks a little too (and is worth less)
                sf::Vector2f mid = o.shape.getPosition() + o.shape.getSize() * 0.5f;
                o.shape.setSize({ 7.f, 7.f });
                o.shape.setPosition(mid - sf::Vector2f(3.5f, 3.5f));
            }
            o.life = 1e9f;                             // ...and never despawns
        }
        if (pullLvl > 0) {
            sf::Vector2f oc = o.shape.getPosition() + o.shape.getSize() * 0.5f;
            sf::Vector2f d = pp - oc;
            float len = std::sqrt(d.x * d.x + d.y * d.y);
            bool inField = std::max(std::abs(d.x), std::abs(d.y)) <= ORB_MAGNET_R[std::min(pullLvl - 1, 2)];
            if (inField && len > 1.f) o.shape.move(d / len * ORB_PULL_SPEED * dt);
        }
        if (player.getBounds().findIntersection(o.shape.getGlobalBounds()))
        {
            if (classic) {   // classic: an orb just heals a little
                if (player.hp < player.maxHp) player.hp = std::min(player.maxHp, player.hp + CLASSIC_ORB_HEAL);
                ++gOrbsCollected;
                sfx(SND_REGEN, 90.f);
                orbPopFx(o.shape.getPosition() + o.shape.getSize() * 0.5f, false, false);
                return true;
            }
            {
                const float osz2 = o.shape.getSize().x;
                const bool big = osz2 > 14.f;
                const bool small = osz2 > 6.5f && osz2 < 8.5f;                                   // a Scatter orb (8) or a shrunk one (7)
                const bool aged = std::abs(osz2 - 9.f) < 0.5f || std::abs(osz2 - 7.f) < 0.5f;   // Scavenger: shrunk orbs give less
                const int  scLvl = std::max(1, upgradeCounts[static_cast<int>(UpgradeID::SCATTER)]);
                const float value = small ? SCATTER_VALUE[std::min(scLvl - 1, 2)] / SCATTER_ORBS : 1.f;
                if (big) charge = 100.f; else charge += orbCharge * value * (aged ? 0.75f : 1.f);
                ++gOrbsCollected;
                sfx(big ? SND_PICK : (small ? SND_ORB_SMALL : SND_ORB), small ? 70.f : 90.f);
                orbPopFx(o.shape.getPosition() + o.shape.getSize() * 0.5f, big, small);
            }
            return true;
        }
        return o.isDead();
        }), orbs.end());

    gainUpgradesFromCharge();

    // ── Damage helper ─────────────────────────────────────────────────────────
    bool isInvincible = dodgeActive || (phaseSightTimer > 0.f) || vanished;
    auto takeDmg = [&](int dmg, const std::string& src, bool flat = false) {
        if (isInvincible) return;
        if (gAbsorbArmed) {   // Absorb: this one hit heals you for its damage instead
            const int taken = dmg + ((bulwark && !flat) ? BULWARK_EXTRA_DMG : 0);
            player.hp = std::min(player.maxHp, player.hp + taken);
            gAbsorbArmed = false;                                           // used up: strictly one hit
            gAbsorbCd = ABSORB_COOLS[std::min(absorbLvl - 1, 2)];           // the cooldown starts now
            gAbsorbFlash = 0.5f;
            player.invTime = std::max(player.invTime, ABSORB_IFRAMES[std::min(absorbLvl - 1, 2)]);   // brief invincibility so nothing else lands at once
            sfx(SND_REGEN, 100.f);
            return;
        }
        int luckyLvl = upgradeCounts[static_cast<int>(UpgradeID::LUCKY)];
        if (luckyLvl > 0 && static_cast<float>(rand() % 100) < LUCKY_CHANCE[std::min(luckyLvl - 1, 2)]) {
            gLuckyFlash = 0.5f;          // lucky! the hit is negated
            sfx(SND_LUCKY, 90.f);
            return;
        }
        if (shieldActive && shieldLevel > 0) {
            shieldActive = false;
            shieldRecharge = SHIELD_SHORT[std::min(shieldLevel - 1, 2)];
            gShieldPenalized = false;
            sfx(SND_SHIELD, 100.f);
            return;
        }
        if (!flat && upgradeCounts[static_cast<int>(UpgradeID::ADAPTIVE)] > 0) {
            if (!gAdaptiveUsed) { dmg = std::min(dmg, ADAPTIVE_FIRST_MAX_DMG); gAdaptiveUsed = true; }   // the first hit of a phase is capped; the rest are normal
        }
        int hp0 = player.hp;
        const int glassMul = (upgradeCounts[static_cast<int>(UpgradeID::GLASS)] > 0) ? GLASS_DMG_MUL : 1;   // Glass: every hit hurts double
        player.damage((dmg + ((bulwark && !flat) ? BULWARK_EXTRA_DMG : 0)) * glassMul);
        if (player.hp < hp0) gKiller = src;
        int lsIdx = static_cast<int>(UpgradeID::LAST_STAND);
        if (player.hp <= 0 && upgradeCounts[lsIdx] > 0 && !lastStandUsed) {
            player.hp = 1;
            lastStandUsed = true;
            sfx(SND_LASTSTAND, 100.f);
            phaseChanging = true;
        }
        };

    // ── Attack updates ────────────────────────────────────────────────────────
    {   // glow timers
        if (gHitGlow > 0.f)    gHitGlow = std::max(0.f, gHitGlow - dt * 1.8f);
        if (gLuckyFlash > 0.f) gLuckyFlash -= dt;
        if (gCrushCd > 0.f)    gCrushCd -= dt;
    }
    // while invisible or vanished, homing (hunting) shots chase a decoy point well away from you
    sf::Vector2f homeTarget = pp;
    if (gInvisTimer > 0.f || gVanishTimer > 0.f) {
        homeTarget = pp + sf::Vector2f(std::cos(gRunTime * 1.3f) * 150.f, std::sin(gRunTime * 1.1f) * 150.f);
        homeTarget.x = std::clamp(homeTarget.x, box.position.x, box.position.x + box.size.x);
        homeTarget.y = std::clamp(homeTarget.y, box.position.y, box.position.y + box.size.y);
    }
    int grazeLvl = upgradeCounts[static_cast<int>(UpgradeID::GRAZE)];
    int auraLvl = upgradeCounts[static_cast<int>(UpgradeID::SLOW_AURA)];
    sf::FloatRect pBounds = player.getBounds();
    sf::FloatRect grazeBox(
        pBounds.position - sf::Vector2f(GRAZE_MARGIN, GRAZE_MARGIN),
        pBounds.size + sf::Vector2f(GRAZE_MARGIN * 2.f, GRAZE_MARGIN * 2.f));
    sf::FloatRect mirrorBox(pBounds.position - sf::Vector2f(7.f, 7.f),
        pBounds.size + sf::Vector2f(14.f, 14.f));
    for (auto& a : attacks) {
        float auraMul = 1.f;   // Slow Aura: shots very close to you crawl
        if (auraLvl > 0 && a.active && !a.isPushing) {
            sf::Vector2f ad = a.shape.getPosition() - pp;
            if (std::max(std::abs(ad.x), std::abs(ad.y)) <= AURA_R[std::min(auraLvl - 1, 2)])
                auraMul = AURA_MUL[std::min(auraLvl - 1, 2)];
        }
        a.update(dt * timeScale * auraMul, homeTarget);

        // Mirror: bounce the shot straight back away from the player (it can't hurt you)
        if (mirrorActive && a.active && !a.isPushing &&
            mirrorBox.findIntersection(a.shape.getGlobalBounds())) {
            sf::Vector2f away = a.shape.getPosition() - pp;
            float al = std::sqrt(away.x * away.x + away.y * away.y);
            if (al < 0.001f) away = -a.vel; else away /= al;
            float sp = std::max(150.f, std::sqrt(a.vel.x * a.vel.x + a.vel.y * a.vel.y));
            a.vel = nrm(away) * sp;
            a.isHoming = false;
            a.accel = 0.f;
            if (gMirrorSfxCd <= 0.f) { sfx(SND_MIRROR, 55.f); gMirrorSfxCd = 0.1f; }
            continue;
        }
        if (!vanished && a.active && player.getBounds().findIntersection(a.shape.getGlobalBounds())) {
            if (a.isPushing) {
                if (!bulwark) player.shape.move(a.vel * dt * timeScale * 2.f);
                else if (gCrushCd <= 0.f) {            // Bulwark can't be pushed, so it gets crushed instead
                    takeDmg(1, "CRUSHED BY A SLAB", true);
                    gCrushCd = 1.f;
                }
            }
            else {
                takeDmg(a.dmg, attackName(a));
                a.active = false;
            }
        }
        else if (grazeLvl > 0 && a.active && !a.isPushing && gGrazeCd <= 0.f &&
            grazeBox.findIntersection(a.shape.getGlobalBounds())) {
            gGrazeCd = GRAZE_COOLDOWN;
            ++gGrazes;
            sfx(SND_GRAZE, 60.f);
            // a graze sometimes heals 1 HP (no passive healing in BLIGHT)
            if (currentPhase != PhaseType::BLIGHT && player.hp < player.maxHp &&
                static_cast<float>(rand() % 100) < GRAZE_HEAL_CHANCE[std::min(grazeLvl - 1, 2)]) {
                player.hp++;
                ++gGrazeHeals;
                sfx(SND_REGEN, 70.f);
            }
        }
    }
    // Drain spawn queues from splitters
    {
        std::vector<Attack> extras;
        for (auto& a : attacks)
            for (auto& child : a.spawnQueue)
                extras.push_back(std::move(child));
        for (auto& a : attacks) a.spawnQueue.clear();
        for (auto& e : extras) attacks.push_back(std::move(e));
    }
    attacks.erase(std::remove_if(attacks.begin(), attacks.end(),
        [](Attack& a) { return a.isDead(); }), attacks.end());

    for (auto& l : lasers) {
        bool wasOn = l.active;
        l.update(dt * timeScale);
        if (!wasOn && l.active) sfx(SND_LASER, 60.f);
        if (l.hitsPlayer(player.getBounds())) takeDmg(l.dmg, laserName(l));
    }
    lasers.erase(std::remove_if(lasers.begin(), lasers.end(),
        [](Laser& l) { return l.done; }), lasers.end());

    for (auto& w : warnings) w.update(dt);
    warnings.erase(std::remove_if(warnings.begin(), warnings.end(),
        [](Warning& w) { return w.isDead(); }), warnings.end());
    for (auto& p : pathTeles) p.timer -= dt;
    pathTeles.erase(std::remove_if(pathTeles.begin(), pathTeles.end(),
        [](PathTele& p) { return p.timer <= 0.f; }), pathTeles.end());

    // ── Mines ─────────────────────────────────────────────────────────────────
    for (auto& m : mines) {
        bool wasExploding = m.exploding;
        m.update(dt);
        if (!wasExploding && m.exploding) sfx(SND_MINE, 70.f);
        if (!m.exploding && m.active && m.hitsPlayer(player.getBounds())) {
            takeDmg(m.dmg, "MINE");
            m.startExplode();
            sfx(SND_MINE, 70.f);
        }
    }
    mines.erase(std::remove_if(mines.begin(), mines.end(),
        [](Mine& m) { return m.isDead(); }), mines.end());

    // ── Toxic zones (BLIGHT): damage over time ────────────────────────────────
    if (gDotCd > 0.f) gDotCd -= dt;
    for (auto& z : dotZones) z.update(dt);
    dotZones.erase(std::remove_if(dotZones.begin(), dotZones.end(),
        [](DotZone& z) { return z.isDead(); }), dotZones.end());
    if (gDotCd <= 0.f) {
        for (auto& z : dotZones) {
            if (z.isActive() && z.contains(player.getBounds())) {
                float zs; int zb, zl;
                getDiff(zs, zb, zl);
                takeDmg(std::max(1, (zb + 1) / 2), "TOXIC ZONE");
                gDotCd = 0.6f;
                break;
            }
        }
    }

    // BLIGHT: a big empty pocket that stays safe for ~3 s gets a zone dropped into it
    if (currentPhase == PhaseType::BLIGHT && !phaseChanging) {
        sf::Vector2f dp;
        if (findDeadSpace(box, dotZones, dp)) {
            gDeadTimer += dt;
            if (gDeadTimer > 3.f && dotZones.size() < 12) {
                gDeadTimer = 0.f;
                reseedEvent(seed, EV_TOXIC);
                findDeadSpace(box, dotZones, dp);   // re-pick the pocket from the seeded stream
                float zx = dp.x + 7.f, zy = dp.y + 7.f;     // 50x50 zone centred in the empty pocket
                dotZones.push_back(DotZone(sf::Vector2f(zx, zy), sf::Vector2f(50.f, 50.f),
                    7.5f + static_cast<float>(prand() % 4), 1.4f));
                addWarning(0, zx + 25.f, 45.f, COL_SLOW, 1.3f);
                addWarning(1, zx + 25.f, 45.f, COL_SLOW, 1.3f);
                addWarning(2, zy + 25.f, 45.f, COL_SLOW, 1.3f);
                addWarning(3, zy + 25.f, 45.f, COL_SLOW, 1.3f);
            }
        }
        else gDeadTimer = 0.f;
    }
    else gDeadTimer = 0.f;

    // ── Slow zones ────────────────────────────────────────────────────────────
    for (auto& sz : slowZones) sz.update(dt);
    slowZones.erase(std::remove_if(slowZones.begin(), slowZones.end(),
        [](SlowZone& sz) { return sz.isDead(); }), slowZones.end());

    if (attract) player.hp = player.maxHp;
    else if (pacifist) { player.maxHp = PACIFIST_HP; player.hp = PACIFIST_HP; }   // invincible: health never drops
    else if (player.hp <= 0) { isDead = true; gDeathT = 0.f; gShardsSpawned = false; gShards.clear(); sfx(SND_DEATH, 100.f); }

    if (musicLoaded && !attract) {
        float pitch = std::min(1.6f, 1.0f + (difficultyFactor - 1.0f) * 0.08f);
        gMusicPitch += std::clamp(pitch - gMusicPitch, -dt * 1.5f, dt * 1.5f);   // eases back up after the upgrade screen
        music.setPitch(gMusicPitch);
    }
}