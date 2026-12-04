// patterns.cpp - every attack pattern, laser, mine and zone spawner
#include "game_internal.h"

void Game::addWarning(int side, float centre, float span, sf::Color col, float dur) {
    const float G = WARN_BAR_GAP, T = WARN_BAR_THICKNESS;
    float bx = box.position.x, by = box.position.y;
    float bw = box.size.x, bh = box.size.y;
    sf::Vector2f pos, sz;
    if (side == 0) { pos = sf::Vector2f(centre - span * .5f, by - T - G);       sz = sf::Vector2f(span, T); }
    else if (side == 1) { pos = sf::Vector2f(centre - span * .5f, by + bh + G);      sz = sf::Vector2f(span, T); }
    else if (side == 2) { pos = sf::Vector2f(bx - T - G, centre - span * .5f); sz = sf::Vector2f(T, span); }
    else { pos = sf::Vector2f(bx + bw + G, centre - span * .5f); sz = sf::Vector2f(T, span); }
    warnings.push_back(Warning(pos, sz, phaseShade(col), dur));
}

// Box split: a wall (same as the arena edge) cuts the arena in half and seals the
// player into the half they are standing in. Longer warning than other attacks.
void Game::spawnBoxSplit() {
    if (isShrunk || shrinkTelegraph > 0.f || gSplitTele > 0.f || gSplitTimer > 0.f) return;
    gSplitVertical = (prand() % 2 == 0);
    gSplitTele = BOXSPLIT_TELEGRAPH;
    float bx = box.position.x, by = box.position.y, bw = box.size.x, bh = box.size.y;
    if (gSplitVertical) {
        float x = bx + bw * 0.5f;
        addWarning(0, x, BOXSPLIT_WARN_SPAN, pal::WHITE(), BOXSPLIT_WARN_TIME);
        addWarning(1, x, BOXSPLIT_WARN_SPAN, pal::WHITE(), BOXSPLIT_WARN_TIME);
        pathTeles.push_back({ sf::Vector2f(x, by), sf::Vector2f(x, by + bh), BOXSPLIT_TELEGRAPH, BOXSPLIT_TELEGRAPH, phaseShade(pal::WHITE()), false });
    }
    else {
        float y = by + bh * 0.5f;
        addWarning(2, y, BOXSPLIT_WARN_SPAN, pal::WHITE(), BOXSPLIT_WARN_TIME);
        addWarning(3, y, BOXSPLIT_WARN_SPAN, pal::WHITE(), BOXSPLIT_WARN_TIME);
        pathTeles.push_back({ sf::Vector2f(bx, y), sf::Vector2f(bx + bw, y), BOXSPLIT_TELEGRAPH, BOXSPLIT_TELEGRAPH, phaseShade(pal::WHITE()), false });
    }
    sfx(SND_SHRINK, 70.f);
}

// ── Laser spawners ────────────────────────────────────────────────────────────

void Game::spawnSingleLaser() {
    float spd; int bDmg, lDmg;
    getDiff(spd, bDmg, lDmg);
    bool  horiz = prand() % 2 == 0;
    float pos = horiz
        ? box.position.y + SPAWN_MARGIN + prand() % (int)(box.size.y - 2.f * SPAWN_MARGIN)
        : box.position.x + SPAWN_MARGIN + prand() % (int)(box.size.x - 2.f * SPAWN_MARGIN);
    lasers.push_back(Laser(horiz, pos, box, lDmg));
    if (horiz) { addWarning(2, pos, LASER_W, pal::c(COL_LASER), WARNING_TIME); addWarning(3, pos, LASER_W, pal::c(COL_LASER), WARNING_TIME); }
    else { addWarning(0, pos, LASER_W, pal::c(COL_LASER), WARNING_TIME); addWarning(1, pos, LASER_W, pal::c(COL_LASER), WARNING_TIME); }
}

// Aimed laser: locks onto the player's CURRENT row/column (sometimes both), shorter warning
void Game::spawnAimedLaser() {
    float spd; int bDmg, lDmg;
    getDiff(spd, bDmg, lDmg);
    sf::Vector2f c = player.getCenter();
    if (gInvisTimer > 0.f || gVanishTimer > 0.f) {   // can't see you: the laser locks onto the wrong row / column
        c.x += (AIMED_LASER_BLIND_OFFSET + static_cast<float>(prand() % AIMED_LASER_BLIND_VAR)) * (prand() % 2 ? 1.f : -1.f);
        c.y += (AIMED_LASER_BLIND_OFFSET + static_cast<float>(prand() % AIMED_LASER_BLIND_VAR)) * (prand() % 2 ? 1.f : -1.f);
    }
    bool horiz = prand() % 2 == 0;
    bool both = prand() % AIMED_LASER_BOTH_ONE_IN == 0;
    const float TELE = AIMED_LASER_TELEGRAPH;
    auto add = [&](bool h) {
        float pos = h ? std::clamp(c.y, box.position.y + 8.f, box.position.y + box.size.y - 8.f)
            : std::clamp(c.x, box.position.x + 8.f, box.position.x + box.size.x - 8.f);
        lasers.push_back(Laser(h, pos, box, lDmg));
        lasers.back().telegraphTimer = TELE;
        if (h) { addWarning(2, pos, LASER_W, pal::c(COL_LASER), TELE); addWarning(3, pos, LASER_W, pal::c(COL_LASER), TELE); }
        else { addWarning(0, pos, LASER_W, pal::c(COL_LASER), TELE); addWarning(1, pos, LASER_W, pal::c(COL_LASER), TELE); }
        };
    add(horiz);
    if (both) add(!horiz);
}

void Game::spawnLaserSeries() {
    float spd; int bDmg, lDmg;
    getDiff(spd, bDmg, lDmg);
    bool horiz = prand() % 2 == 0;
    int  safeIdx = prand() % LASER_SERIES_LANES;
    if (horiz) {
        float stripH = box.size.y / LASER_SERIES_LANES;
        for (int i = 0; i < LASER_SERIES_LANES; ++i) {
            if (i == safeIdx) continue;
            float y = box.position.y + (i + 0.5f) * stripH;
            lasers.push_back(Laser(true, y, box, lDmg));
            addWarning(2, y, LASER_W, pal::c(COL_LASER), WARNING_TIME);
            addWarning(3, y, LASER_W, pal::c(COL_LASER), WARNING_TIME);
        }
    }
    else {
        float stripW = box.size.x / LASER_SERIES_LANES;
        for (int i = 0; i < LASER_SERIES_LANES; ++i) {
            if (i == safeIdx) continue;
            float x = box.position.x + (i + 0.5f) * stripW;
            lasers.push_back(Laser(false, x, box, lDmg));
            addWarning(0, x, LASER_W, pal::c(COL_LASER), WARNING_TIME);
            addWarning(1, x, LASER_W, pal::c(COL_LASER), WARNING_TIME);
        }
    }
}

void Game::spawnHalfLaser() {
    // Only one half-map laser at a time: skip while another is still telegraphing/firing
    for (const auto& l : lasers)
        if (l.isSlab && !l.done) return;
    float spd; int bDmg, lDmg;
    getDiff(spd, bDmg, lDmg);
    bool  horiz = prand() % 2 == 0;
    bool  dangerFirst = prand() % 2 == 0;
    float sFrac = dangerFirst ? 0.f : 0.5f;
    float eFrac = dangerFirst ? 0.5f : 1.0f;
    lasers.push_back(Laser(horiz, 0.f, box, lDmg, sFrac, eFrac, true));

    if (horiz) {
        float dangerCentreY = box.position.y + (sFrac + eFrac) * 0.5f * box.size.y;
        float dangerSpanY = (eFrac - sFrac) * box.size.y;
        float arenaHCentreX = box.position.x + box.size.x * 0.5f;
        addWarning(2, dangerCentreY, dangerSpanY, pal::c(COL_LASER), WARNING_TIME);
        addWarning(3, dangerCentreY, dangerSpanY, pal::c(COL_LASER), WARNING_TIME);
        if (dangerFirst) addWarning(0, arenaHCentreX, box.size.x, pal::c(COL_LASER), WARNING_TIME);
        else             addWarning(1, arenaHCentreX, box.size.x, pal::c(COL_LASER), WARNING_TIME);
    }
    else {
        float dangerCentreX = box.position.x + (sFrac + eFrac) * 0.5f * box.size.x;
        float dangerSpanX = (eFrac - sFrac) * box.size.x;
        float arenaVCentreY = box.position.y + box.size.y * 0.5f;
        addWarning(0, dangerCentreX, dangerSpanX, pal::c(COL_LASER), WARNING_TIME);
        addWarning(1, dangerCentreX, dangerSpanX, pal::c(COL_LASER), WARNING_TIME);
        if (dangerFirst) addWarning(2, arenaVCentreY, box.size.y, pal::c(COL_LASER), WARNING_TIME);
        else             addWarning(3, arenaVCentreY, box.size.y, pal::c(COL_LASER), WARNING_TIME);
    }
}

void Game::spawnCrossLaser() {
    float spd; int bDmg, lDmg;
    getDiff(spd, bDmg, lDmg);

    float hy = box.position.y + SPAWN_MARGIN + prand() % (int)(box.size.y - 2.f * SPAWN_MARGIN);
    float vx = box.position.x + SPAWN_MARGIN + prand() % (int)(box.size.x - 2.f * SPAWN_MARGIN);

    lasers.push_back(Laser(true, hy, box, lDmg));
    lasers.push_back(Laser(false, vx, box, lDmg));

    addWarning(2, hy, LASER_W, pal::c(COL_LASER), WARNING_TIME);
    addWarning(3, hy, LASER_W, pal::c(COL_LASER), WARNING_TIME);
    addWarning(0, vx, LASER_W, pal::c(COL_LASER), WARNING_TIME);
    addWarning(1, vx, LASER_W, pal::c(COL_LASER), WARNING_TIME);
}

// ── Rotating laser: spins around arena centre ─────────────────────────────────
void Game::spawnRotatingLaser() {
    float spd; int bDmg, lDmg;
    getDiff(spd, bDmg, lDmg);

    sf::Vector2f pivot(
        box.position.x + box.size.x * 0.5f,
        box.position.y + box.size.y * 0.5f);
    float halfLen = std::max(box.size.x, box.size.y) * ROT_LASER_REACH;
    float startAngle = static_cast<float>(prand() % 360);
    float spinSpd = (prand() % 2 == 0 ? 1.f : -1.f) *
        (ROT_SPIN_BASE + difficultyFactor * ROT_SPIN_PER_DIFFICULTY);  // deg/sec

    lasers.push_back(Laser::makeRotating(pivot, startAngle, spinSpd, halfLen, box, lDmg));

    // Warn exactly where the beam starts: one beam-width marker on the arena
    // edge at each end of the beam.
    float cx = pivot.x;
    float cy = pivot.y;
    float rad = startAngle * DEG2RAD;
    sf::Vector2f bdir(std::cos(rad), std::sin(rad));
    for (int sgn = -1; sgn <= 1; sgn += 2) {
        sf::Vector2f d = bdir * static_cast<float>(sgn);
        float tx = std::abs(d.x) > 0.0001f
            ? (d.x > 0.f ? box.position.x + box.size.x - cx : cx - box.position.x) / std::abs(d.x)
            : 1e9f;
        float ty = std::abs(d.y) > 0.0001f
            ? (d.y > 0.f ? box.position.y + box.size.y - cy : cy - box.position.y) / std::abs(d.y)
            : 1e9f;
        if (tx < ty) addWarning(d.x > 0.f ? 3 : 2, cy + d.y * tx, ROT_LASER_W, pal::c(COL_LASER), WARNING_TIME);
        else         addWarning(d.y > 0.f ? 1 : 0, cx + d.x * ty, ROT_LASER_W, pal::c(COL_LASER), WARNING_TIME);
    }
}

// ── Mines ─────────────────────────────────────────────────────────────────────
void Game::spawnMines() {
    float spd; int bDmg, lDmg;
    getDiff(spd, bDmg, lDmg);

    int count = MINE_COUNT_MIN + prand() % MINE_COUNT_VAR;
    for (int i = 0; i < count; ++i) {
        float mx = box.position.x + SPAWN_MARGIN + prand() % (int)(box.size.x - 2.f * SPAWN_MARGIN);
        float my = box.position.y + SPAWN_MARGIN + prand() % (int)(box.size.y - 2.f * SPAWN_MARGIN);
        // Fuse must be strictly longer than the warning duration (1.5f) so the
        // mine only becomes active after the warning has finished.
        float fuse = MINE_FUSE_MIN + (prand() % MINE_FUSE_STEPS) * MINE_FUSE_STEP;
        mines.push_back(Mine(sf::Vector2f(mx, my), fuse, MINE_EXPLODE_TIME, bDmg + MINE_EXTRA_DMG));

        addWarning(0, mx, MINE_WARN_SPAN, COL_MINE, WARNING_TIME);
        addWarning(1, mx, MINE_WARN_SPAN, COL_MINE, WARNING_TIME);
        addWarning(2, my, MINE_WARN_SPAN, COL_MINE, WARNING_TIME);
        addWarning(3, my, MINE_WARN_SPAN, COL_MINE, WARNING_TIME);
    }
}

// ── Slow zone ─────────────────────────────────────────────────────────────────
void Game::spawnSlowZone() {
    sfx(SND_SLOW, 45.f);
    float w = SLOWZONE_MIN_W + prand() % SLOWZONE_W_VAR;
    float h = SLOWZONE_MIN_H + prand() % SLOWZONE_H_VAR;
    float sx = box.position.x + SLOWZONE_MARGIN + prand() % (int)(box.size.x - w - 2.f * SLOWZONE_MARGIN);
    float sy = box.position.y + SLOWZONE_MARGIN + prand() % (int)(box.size.y - h - 2.f * SLOWZONE_MARGIN);
    float dur = SLOWZONE_MIN_TIME + prand() % SLOWZONE_TIME_VAR;
    // Delay slow zone activation until after warnings expire (1.5s warning + small buffer)
    slowZones.push_back(SlowZone(sf::Vector2f(sx, sy), sf::Vector2f(w, h), dur, SLOWZONE_ACTIVATE_DELAY, SLOWZONE_SLOW_FACTOR, phaseShade(COL_SLOW)));

    float cx = sx + w * 0.5f;
    float cy = sy + h * 0.5f;
    addWarning(0, cx, w * 0.9f, COL_SLOW, WARNING_TIME);
    addWarning(1, cx, w * 0.9f, COL_SLOW, WARNING_TIME);
    addWarning(2, cy, h * 0.9f, COL_SLOW, WARNING_TIME);
    addWarning(3, cy, h * 0.9f, COL_SLOW, WARNING_TIME);
}

// ── Attack patterns ───────────────────────────────────────────────────────────

void Game::spawnPattern() {
    gShadeJitter = static_cast<float>(prand() % 1000) / 1000.f * 0.75f - 0.3f;   // new shade for this attack
    float spd; int bDmg, lDmg;
    getDiff(spd, bDmg, lDmg);
    sf::Vector2f pp = player.getCenter();
    float bx = box.position.x, by = box.position.y;
    float bw = box.size.x, bh = box.size.y;
    const float T = PATTERN_TELEGRAPH;

    // VOID: nearly no telegraph – just a few frames
    float tele = T;
    if (currentPhase == PhaseType::VOID) tele = VOID_TELEGRAPH;
    if (currentPhase == PhaseType::ECHO) tele = ECHO_TELEGRAPH;

    // The phase table decides which patterns a phase draws from (see phase_data.h)
    int pick = 0;
    {
        const std::vector<int>& pool = PHASES[static_cast<int>(currentPhase)].pool;
        if (pool.size() == 1) pick = pool[0];
        else if (!pool.empty()) pick = pool[prand() % pool.size()];
    }

    // No pushing attacks while the arena is smaller than normal
    if (isShrunk || gSplitTimer > 0.f || gSplitTele > 0.f) {
        bool isPush = (pick >= PAT_PUSH_SIDES && pick <= PAT_PUSH_CORRIDORS) || (pick >= PAT_DOOR_WALL && pick <= PAT_COMB);
        if (isPush) { static const int alt[] = { PAT_MINES, PAT_MINES, PAT_RANDOM_RADIAL, PAT_DECEL_RING, PAT_DECEL_RING }; pick = alt[prand() % 5]; }
    }

    // In VOID phase all bullet colours are desaturated grey
    auto voidCol = [&](sf::Color base) -> sf::Color { return phaseShade(base); };   // every attack = a shade of the phase colour

    // Lays out k equal bars across `total` px with IDENTICAL gaps at both ends
    // and between every bar (so the pattern is perfectly symmetric).
    auto lanes = [](float total, const LaneSpec& s, int& k, float& bar, float& gap) {
        int kMax = std::max(s.kMin, std::min(s.kCap, static_cast<int>((total - s.gapMin) / (s.minBar + s.gapMin))));
        k = s.kMin + prand() % (kMax - s.kMin + 1);
        gap = s.gapMin + static_cast<float>(prand() % static_cast<int>(s.gapSpan + 1.f));
        bar = std::max(s.minBar, (total - (k + 1) * gap) / k);
        gap = (total - k * bar) / (k + 1);
        };

    // Aimed shots are not perfect: ~35% of them miss by roughly 5-10 degrees
    auto aim = [](sf::Vector2f d) -> sf::Vector2f {
        float ang;
        if (gInvisTimer > 0.f || gVanishTimer > 0.f)   // invisible / vanished: aimed shots miss badly (20-40 degrees)
            ang = (AIM_BLIND_MIN_RAD + static_cast<float>(prand() % 35) * AIM_BLIND_STEP_RAD) * (prand() % 2 ? 1.f : -1.f);
        else if (prand() % 100 >= AIM_MISS_PERCENT) return d;
        else ang = (AIM_MISS_MIN_RAD + static_cast<float>(prand() % 8) * AIM_MISS_STEP_RAD) * (prand() % 2 ? 1.f : -1.f);
        float c = std::cos(ang), s = std::sin(ang);
        return sf::Vector2f(d.x * c - d.y * s, d.x * s + d.y * c);
        };

    const std::size_t firstNew = attacks.size();
    switch (pick) {
        // ── Corner shots ───────────────────────────────────────────────────────
    case PAT_CORNER_SHOTS: {
        sf::Vector2f c[4] = {
            { 0.f, 0.f }, { (float)LW, 0.f },
            { 0.f, (float)LH }, { (float)LW, (float)LH }
        };
        for (int i = 0; i < 4; ++i)
            attacks.push_back(Attack(c[i], aim(nrm(pp - c[i])) * spd, voidCol(pal::c(COL_PLAIN)),
                BULLET_SMALL, false, false, tele, -1.f, bDmg));
        if (currentPhase != PhaseType::VOID) {
            addWarning(0, bx + 15.f, 28.f, pal::c(COL_PLAIN), tele);
            addWarning(0, bx + bw - 15.f, 28.f, pal::c(COL_PLAIN), tele);
            addWarning(1, bx + 15.f, 28.f, pal::c(COL_PLAIN), tele);
            addWarning(1, bx + bw - 15.f, 28.f, pal::c(COL_PLAIN), tele);
        }
        break;
    }
                         // ── Wall rain (top/bottom/left/right) ────────────────────────────────
    case PAT_WALL_RAIN_TOP: {
        float gx = bx + prand() % (int)(bw - RAIN_GAP_W);
        for (float x = bx; x < bx + bw; x += RAIN_SPACING)
            if (x < gx || x > gx + RAIN_GAP_W)
                attacks.push_back(Attack({ x, -RAIN_OFFSCREEN }, { 0.f, spd * RAIN_SPEED_MUL }, voidCol(pal::c(COL_PLAIN)),
                    BULLET_SMALL, false, false, tele, -1.f, bDmg));
        if (currentPhase != PhaseType::VOID)
            addWarning(0, bx + bw * .5f, bw * WARN_SPAN_WIDE, pal::c(COL_PLAIN), tele);
        break;
    }
    case PAT_WALL_RAIN_BOTTOM: {
        float gx = bx + prand() % (int)(bw - RAIN_GAP_W);
        for (float x = bx; x < bx + bw; x += RAIN_SPACING)
            if (x < gx || x > gx + RAIN_GAP_W)
                attacks.push_back(Attack({ x, (float)LH + RAIN_OFFSCREEN }, { 0.f, -spd * RAIN_SPEED_MUL }, voidCol(pal::c(COL_PLAIN)),
                    BULLET_SMALL, false, false, tele, -1.f, bDmg));
        if (currentPhase != PhaseType::VOID)
            addWarning(1, bx + bw * .5f, bw * WARN_SPAN_WIDE, pal::c(COL_PLAIN), tele);
        break;
    }
    case PAT_WALL_RAIN_LEFT: {
        float gy = by + prand() % (int)(bh - RAIN_GAP_H);
        for (float y = by; y < by + bh; y += RAIN_SPACING)
            if (y < gy || y > gy + RAIN_GAP_H)
                attacks.push_back(Attack({ -RAIN_OFFSCREEN, y }, { spd * RAIN_SPEED_MUL, 0.f }, voidCol(pal::c(COL_PLAIN)),
                    BULLET_SMALL, false, false, tele, -1.f, bDmg));
        if (currentPhase != PhaseType::VOID)
            addWarning(2, by + bh * .5f, bh * WARN_SPAN_WIDE, pal::c(COL_PLAIN), tele);
        break;
    }
    case PAT_WALL_RAIN_RIGHT: {
        float gy = by + prand() % (int)(bh - RAIN_GAP_H);
        for (float y = by; y < by + bh; y += RAIN_SPACING)
            if (y < gy || y > gy + RAIN_GAP_H)
                attacks.push_back(Attack({ (float)LW + RAIN_OFFSCREEN, y }, { -spd * RAIN_SPEED_MUL, 0.f }, voidCol(pal::c(COL_PLAIN)),
                    BULLET_SMALL, false, false, tele, -1.f, bDmg));
        if (currentPhase != PhaseType::VOID)
            addWarning(3, by + bh * .5f, bh * WARN_SPAN_WIDE, pal::c(COL_PLAIN), tele);
        break;
    }
                            // ── Cardinal burst (4-way) ─────────────────────────────────────────────
    case PAT_CARDINAL_BURST: {
        for (int i = 0; i < 4; ++i) {
            float a = i * 90.f * DEG2RAD;
            attacks.push_back(Attack(ARENA_CENTRE,
                { std::cos(a) * spd, std::sin(a) * spd }, voidCol(pal::c(COL_PLAIN)),
                BULLET_LARGE, false, false, tele, -1.f, bDmg));
        }
        if (currentPhase != PhaseType::VOID) {
            addWarning(0, bx + bw * .5f, CARDINAL_WARN_SPAN, pal::c(COL_PLAIN), tele);
            addWarning(1, bx + bw * .5f, CARDINAL_WARN_SPAN, pal::c(COL_PLAIN), tele);
            addWarning(2, by + bh * .5f, CARDINAL_WARN_SPAN, pal::c(COL_PLAIN), tele);
            addWarning(3, by + bh * .5f, CARDINAL_WARN_SPAN, pal::c(COL_PLAIN), tele);
        }
        break;
    }
                           // ── 8-way radial burst ─────────────────────────────────────────────────
    case PAT_RADIAL_8: {
        for (int i = 0; i < 8; ++i) {
            float a = i * 45.f * DEG2RAD;
            attacks.push_back(Attack(ARENA_CENTRE,
                { std::cos(a) * spd * RADIAL8_SPEED_MUL, std::sin(a) * spd * RADIAL8_SPEED_MUL }, voidCol(pal::c(COL_PLAIN)),
                BULLET_MEDIUM, false, false, tele, -1.f, bDmg));
        }
        if (currentPhase != PhaseType::VOID) {
            addWarning(0, bx + bw * .5f, bw * RADIAL8_WARN_FRAC, pal::c(COL_PLAIN), tele);
            addWarning(1, bx + bw * .5f, bw * RADIAL8_WARN_FRAC, pal::c(COL_PLAIN), tele);
            addWarning(2, by + bh * .5f, bh * RADIAL8_WARN_FRAC, pal::c(COL_PLAIN), tele);
            addWarning(3, by + bh * .5f, bh * RADIAL8_WARN_FRAC, pal::c(COL_PLAIN), tele);
        }
        break;
    }
                     // ── Diagonal rain ────────────────────────────────────────────────────
    case PAT_DIAGONAL_RAIN_DOWN: {
        for (float x = bx - DIAG_OVERSHOOT; x < bx + bw + DIAG_OVERSHOOT; x += DIAG_SPACING)
            attacks.push_back(Attack({ x, by - DIAG_OFFSCREEN },
                { spd * DIAG_SIDE_SPEED_MUL, spd * DIAG_FALL_SPEED_MUL }, voidCol(pal::c(COL_PLAIN)),
                BULLET_SMALL, false, false, tele, -1.f, bDmg));
        if (currentPhase != PhaseType::VOID) {
            addWarning(0, bx + bw * .5f, bw * .95f, pal::c(COL_PLAIN), tele);
            addWarning(2, by + bh * .35f, bh * .7f, pal::c(COL_PLAIN), tele);
        }
        break;
    }
    case PAT_DIAGONAL_RAIN_UP: {
        for (float x = bx - DIAG_OVERSHOOT; x < bx + bw + DIAG_OVERSHOOT; x += DIAG_SPACING)
            attacks.push_back(Attack({ x, by + bh + DIAG_OFFSCREEN },
                { -spd * DIAG_SIDE_SPEED_MUL, -spd * DIAG_FALL_SPEED_MUL }, voidCol(pal::c(COL_PLAIN)),
                BULLET_SMALL, false, false, tele, -1.f, bDmg));
        if (currentPhase != PhaseType::VOID) {
            addWarning(1, bx + bw * .5f, bw * .95f, pal::c(COL_PLAIN), tele);
            addWarning(3, by + bh * .65f, bh * .7f, pal::c(COL_PLAIN), tele);
        }
        break;
    }
                             // ── Random radial burst ────────────────────────────────────────────────
    case PAT_RANDOM_RADIAL: {
        float rx = bx + RANDOM_RADIAL_MARGIN + prand() % (int)(bw - 2.f * RANDOM_RADIAL_MARGIN);
        float ry = by + RANDOM_RADIAL_MARGIN + prand() % (int)(bh - 2.f * RANDOM_RADIAL_MARGIN);
        for (int i = 0; i < 8; ++i) {
            float a = i * 45.f * DEG2RAD;
            attacks.push_back(Attack({ rx, ry },
                { std::cos(a) * spd * RANDOM_RADIAL_SPEED_MUL, std::sin(a) * spd * RANDOM_RADIAL_SPEED_MUL }, voidCol(pal::c(COL_PLAIN)),
                BULLET_SMALL, false, false, tele, -1.f, bDmg));
        }
        if (currentPhase != PhaseType::VOID) {
            addWarning(0, bx + bw * .5f, BURST_WARN_SPAN, pal::c(COL_PLAIN), tele);
            addWarning(1, bx + bw * .5f, BURST_WARN_SPAN, pal::c(COL_PLAIN), tele);
            addWarning(2, by + bh * .5f, BURST_WARN_SPAN, pal::c(COL_PLAIN), tele);
            addWarning(3, by + bh * .5f, BURST_WARN_SPAN, pal::c(COL_PLAIN), tele);
        }
        break;
    }
                          // ── Push slabs ─────────────────────────────────────────────────────
    case PAT_PUSH_SIDES: {
        // Side slabs from BOTH sides, same rows: equal, wide gaps top / between / bottom.
        int k; float h, gap;
        lanes(bh, LANES_ROWS, k, h, gap);
        for (int i = 0; i < k; ++i) {
            float cy = by + gap + h * .5f + i * (h + gap);
            attacks.push_back(Attack({ -SLAB_OFFSCREEN_X, cy },
                { spd, 0.f }, voidCol(pal::c(COL_PUSH)), { SLAB_SIDE_THICK, h }, true));
            attacks.push_back(Attack({ (float)LW + SLAB_OFFSCREEN_X, cy },
                { -spd, 0.f }, voidCol(pal::c(COL_PUSH)), { SLAB_SIDE_THICK, h }, true));
            if (currentPhase != PhaseType::VOID) {
                addWarning(2, cy, h, pal::c(COL_PUSH), tele);
                addWarning(3, cy, h, pal::c(COL_PUSH), tele);
            }
        }
        break;
    }
    case PAT_PUSH_RAIN: {
        // Rain of slabs from the top OR bottom (random), equal gaps, random layout.
        int k; float w, gap;
        lanes(bw, LANES_COLUMNS, k, w, gap);
        bool fromTop = prand() % 2 == 0;
        for (int i = 0; i < k; ++i) {
            float cx = bx + gap + w * .5f + i * (w + gap);
            attacks.push_back(Attack({ cx, fromTop ? -SLAB_OFFSCREEN_Y : (float)LH + SLAB_OFFSCREEN_Y },
                { 0.f, fromTop ? spd : -spd }, voidCol(pal::c(COL_PUSH)), { w, SLAB_RAIN_THICK }, true));
            if (currentPhase != PhaseType::VOID)
                addWarning(fromTop ? 0 : 1, cx, w, pal::c(COL_PUSH), tele);
        }
        break;
    }
    case PAT_PUSH_CORRIDORS: {
        // Thin slabs from top AND bottom in the same columns: safe corridors between.
        int k; float w, gap;
        lanes(bw, LANES_COLUMNS, k, w, gap);
        for (int i = 0; i < k; ++i) {
            float cx = bx + gap + w * .5f + i * (w + gap);
            attacks.push_back(Attack({ cx, -SLAB_CORRIDOR_OFFSCREEN },
                { 0.f, spd * SLAB_CORRIDOR_SPEED_MUL }, voidCol(pal::c(COL_PUSH)), { w, SLAB_CORRIDOR_THICK }, true));
            attacks.push_back(Attack({ cx, (float)LH + SLAB_CORRIDOR_OFFSCREEN },
                { 0.f, -spd * SLAB_CORRIDOR_SPEED_MUL }, voidCol(pal::c(COL_PUSH)), { w, SLAB_CORRIDOR_THICK }, true));
            if (currentPhase != PhaseType::VOID) {
                addWarning(0, cx, w, pal::c(COL_PUSH), tele);
                addWarning(1, cx, w, pal::c(COL_PUSH), tele);
            }
        }
        break;
    }
                           // ── Homing trio ───────────────────────────────────────────────────────
    case PAT_HOMING_TRIO: {
        bool  fromLeft = prand() % 2 == 0;
        float sx = fromLeft ? -HOMING_OFFSCREEN : (float)LW + HOMING_OFFSCREEN;
        int   wSide = fromLeft ? 2 : 3;
        for (int i = 0; i < 3; ++i) {
            sf::Vector2f sp(sx, by + HOMING_ROW_START + i * HOMING_ROW_SPACING);
            attacks.push_back(Attack(sp, aim(nrm(pp - sp)) * spd * HOMING_SPEED_MUL,
                voidCol(pal::c(COL_HOME)), BULLET_MEDIUM, false, true, HOMING_TELEGRAPH, HOMING_LIFETIME, bDmg));
        }
        if (currentPhase != PhaseType::VOID)
            addWarning(wSide, by + bh * .5f, bh * WARN_SPAN_WIDE, pal::c(COL_HOME), HOMING_TELEGRAPH);
        break;
    }
                        // ── Mines ─────────────────────────────────────────────────────────────
    case PAT_MINES: {
        spawnMines();
        break;
    }
                  // ── Cross-laser ─────────────────────────────────────────
    case PAT_CROSS_LASER: {
        spawnCrossLaser();
        break;
    }
                        // ── Slow zone ─────────────────────────────────────────────────────────
    case PAT_SLOW_ZONE: {
        spawnSlowZone();
        break;
    }
                      // ── Accelerating fan (5-way) – hot orange ───────────────────────────
    case PAT_ACCEL_FAN: {
        bool  fromTop = prand() % 2 == 0;
        float startX = bx + prand() % (int)bw;
        float startY = fromTop ? by - FAN_OFFSCREEN : by + bh + FAN_OFFSCREEN;
        float baseAngle = fromTop ? 90.f : 270.f;
        for (int i = -2; i <= 2; ++i) {
            float a = (baseAngle + i * FAN_SPREAD_DEG) * DEG2RAD;
            sf::Vector2f v(std::cos(a) * spd * FAN_START_SPEED_MUL, std::sin(a) * spd * FAN_START_SPEED_MUL);
            attacks.push_back(Attack({ startX, startY }, v,
                voidCol(COL_ACCEL), BULLET_MEDIUM, false, false,
                tele, FAN_LIFETIME, bDmg,
                /*accel=*/FAN_ACCEL, /*minSpd=*/0.f, /*maxSpd=*/spd * FAN_MAX_SPEED_MUL));
        }
        if (currentPhase != PhaseType::VOID) {
            int wSide = fromTop ? 0 : 1;
            addWarning(wSide, bx + bw * .5f, bw * .85f, COL_ACCEL, tele);
        }
        break;
    }
                      // ── Decelerating ring – cool blue ─────────────────────────────────────
    case PAT_DECEL_RING: {
        float rx = bx + RANDOM_RADIAL_MARGIN + prand() % (int)(bw - 2.f * RANDOM_RADIAL_MARGIN);
        float ry = by + RANDOM_RADIAL_MARGIN + prand() % (int)(bh - 2.f * RANDOM_RADIAL_MARGIN);
        int   count = RING_COUNT_MIN + prand() % RING_COUNT_VAR;
        for (int i = 0; i < count; ++i) {
            float a = i * (360.f / count) * DEG2RAD;
            sf::Vector2f v(std::cos(a) * spd * RING_SPEED_MUL, std::sin(a) * spd * RING_SPEED_MUL);
            attacks.push_back(Attack({ rx, ry }, v,
                voidCol(COL_DECEL), BULLET_MEDIUM, false, false,
                tele, RING_LIFETIME, bDmg,
                /*accel=*/RING_DECEL, /*minSpd=*/spd * RING_MIN_SPEED_MUL, /*maxSpd=*/9999.f));
        }
        if (currentPhase != PhaseType::VOID) {
            addWarning(0, bx + bw * .5f, 22.f, COL_DECEL, tele);
            addWarning(1, bx + bw * .5f, 22.f, COL_DECEL, tele);
            addWarning(2, by + bh * .5f, 22.f, COL_DECEL, tele);
            addWarning(3, by + bh * .5f, 22.f, COL_DECEL, tele);
        }
        break;
    }
                       // ── Ricochet bullets ─────────────────────────────────────────────────
    case PAT_RICOCHET: {
        bool fromLeft = prand() % 2 == 0;
        float sx = fromLeft ? bx - RICO_OFFSCREEN : bx + bw + RICO_OFFSCREEN;

        float dirX = fromLeft ? spd * RICO_SPEED_MUL : -spd * RICO_SPEED_MUL;

        int   wSide = fromLeft ? 2 : 3;
        int   numBullets = RICO_BULLETS_MIN + prand() % RICO_BULLETS_VAR;
        sf::Color ricoCol = voidCol(RICOCHET_COL);

        for (int i = 0; i < numBullets; ++i) {
            float y = by + 20.f + prand() % (int)(bh - 40);

            float vy = (prand() % 2 == 0 ? 1.f : -1.f) *
                spd * RICO_VERTICAL_SPEED_MUL * (0.3f + (prand() % 5) * 0.12f);

            Attack a({ sx, y }, { dirX, vy }, ricoCol,
                RICOCHET_SIZE, false, false, tele, RICO_LIFETIME, bDmg);

            a.isRicochet = true;
            a.richochetsLeft = RICO_BOUNCES_MIN + prand() % RICO_BOUNCES_VAR;
            a.ricochetBox = box;
            attacks.push_back(std::move(a));
        }

        if (currentPhase != PhaseType::VOID)
            addWarning(wSide, by + bh * .5f, bh * WARN_SPAN_WIDE, RICOCHET_COL, tele);

        break;
    }
                     // ── Splitting bullet ──────────────────────────────────────────────────
    case PAT_SPLITTER: {
        // Splitters always originate from the arena centre so children fan out
        // predictably from the middle of the map.
        sf::Color splitCol = voidCol(SPLITTER_COL); // orange, not yellow
        float cx = bx + bw * 0.5f;
        float cy = by + bh * 0.5f;
        int numSplitters = SPLITTERS_MIN + prand() % SPLITTERS_VAR;
        for (int i = 0; i < numSplitters; ++i) {
            // Random outward direction
            float a = static_cast<float>(prand() % 628) / 100.f;
            sf::Vector2f sv(std::cos(a) * spd * SPLITTER_SPEED_MUL, std::sin(a) * spd * SPLITTER_SPEED_MUL);

            Attack att({ cx, cy }, sv, splitCol, SPLITTER_SIZE, false, false,
                tele, SPLITTER_LIFETIME, bDmg);
            att.isSplitter = true;
            att.splitTimer = SPLITTER_SPLIT_MIN + (prand() % 8) * SPLITTER_SPLIT_STEP;
            att.splitCount = SPLITTER_COUNT;

            // Telegraph only the travel line (up to the point where it splits)
            if (currentPhase != PhaseType::VOID) {
                sf::Vector2f origin(cx, cy);
                sf::Vector2f splitPt = origin + sv * att.splitTimer;
                float life = tele + att.splitTimer + SPLITTER_TELE_EXTRA;
                const sf::Color tc = phaseShade(SPLITTER_COL);
                pathTeles.push_back({ origin, splitPt, life, life, tc, false });   // travel line only
            }
            attacks.push_back(std::move(att));
        }
        // Single centre warning on all four sides
        if (currentPhase != PhaseType::VOID) {
            addWarning(0, cx, SPLITTER_WARN_SPAN, splitCol, tele);
            addWarning(1, cx, SPLITTER_WARN_SPAN, splitCol, tele);
            addWarning(2, cy, SPLITTER_WARN_SPAN, splitCol, tele);
            addWarning(3, cy, SPLITTER_WARN_SPAN, splitCol, tele);
        }
        break;
    }
    case PAT_SINGLE_LASER: {
        spawnSingleLaser();
        break;
    }
    case PAT_HALF_LASER: {
        spawnHalfLaser();
        break;
    }
    case PAT_ROTATING_LASER: {
        spawnRotatingLaser();
        break;
    }
    case PAT_LASER_SERIES: {
        spawnLaserSeries();
        break;
    }
                         // ── Door wall – full wall with one wide opening (sometimes both sides) ──
    case PAT_DOOR_WALL: {
        const float TH = DOOR_SLAB_THICK;
        int   side = prand() % 4;                       // 0 L→R, 1 R→L, 2 T→B, 3 B→T
        float span = (side >= 2) ? bw : bh;
        float gw = DOOR_MIN_W + static_cast<float>(prand() % DOOR_W_VAR);                       // door 50-70 px
        float g0 = DOOR_EDGE_MARGIN + static_cast<float>(prand() % std::max(1, static_cast<int>(span - gw - 2.f * DOOR_EDGE_MARGIN)));
        bool  both = (prand() % DOOR_BOTH_ONE_IN == 0);

        auto slab = [&](int sd, float s0, float len) {
            if (len < 4.f) return;
            float c = s0 + len * 0.5f;
            if (sd < 2) {
                float x0 = (sd == 0) ? -SLAB_OFFSCREEN_X : static_cast<float>(LW) + SLAB_OFFSCREEN_X;
                attacks.push_back(Attack({ x0, by + c }, { sd == 0 ? spd : -spd, 0.f },
                    voidCol(pal::c(COL_PUSH)), { TH, len }, true));
                if (currentPhase != PhaseType::VOID)
                    addWarning(sd == 0 ? 2 : 3, by + c, len, pal::c(COL_PUSH), tele);
            }
            else {
                float y0 = (sd == 2) ? -SLAB_OFFSCREEN_Y : static_cast<float>(LH) + SLAB_OFFSCREEN_Y;
                attacks.push_back(Attack({ bx + c, y0 }, { 0.f, sd == 2 ? spd : -spd },
                    voidCol(pal::c(COL_PUSH)), { len, TH }, true));
                if (currentPhase != PhaseType::VOID)
                    addWarning(sd == 2 ? 0 : 1, bx + c, len, pal::c(COL_PUSH), tele);
            }
            };
        for (int pass = 0; pass < (both ? 2 : 1); ++pass) {
            int sd = (pass == 0) ? side : (side ^ 1);   // same door position on both sides
            slab(sd, 0.f, g0);
            slab(sd, g0 + gw, span - g0 - gw);
        }
        break;
    }
                      // ── Cascade – slabs fall one after another across the arena ────────
    case PAT_CASCADE: {
        int k; float w, gap;
        lanes(bw, LANES_CASCADE, k, w, gap);
        bool ltr = (prand() % 2 == 0);
        bool fromTop = (prand() % 2 == 0);
        for (int i = 0; i < k; ++i) {
            int   idx = ltr ? i : (k - 1 - i);
            float cx = bx + gap + w * .5f + idx * (w + gap);
            float t = tele + i * CASCADE_STAGGER;                       // staggered release
            attacks.push_back(Attack({ cx, fromTop ? -SLAB_OFFSCREEN_Y : static_cast<float>(LH) + SLAB_OFFSCREEN_Y },
                { 0.f, fromTop ? spd : -spd }, voidCol(pal::c(COL_PUSH)), { w, SLAB_CASCADE_THICK }, true, false, t));
            if (currentPhase != PhaseType::VOID)
                addWarning(fromTop ? 0 : 1, cx, w, pal::c(COL_PUSH), t);
        }
        break;
    }
                    // ── Comb – rows alternate between entering from the left and right ──
    case PAT_COMB: {
        int k; float h, gap;
        lanes(bh, LANES_ROWS, k, h, gap);
        bool startLeft = (prand() % 2 == 0);
        for (int i = 0; i < k; ++i) {
            float cy = by + gap + h * .5f + i * (h + gap);
            bool fromLeft = ((i % 2 == 0) == startLeft);
            attacks.push_back(Attack({ fromLeft ? -SLAB_OFFSCREEN_X : static_cast<float>(LW) + SLAB_OFFSCREEN_X, cy },
                { fromLeft ? spd : -spd, 0.f }, voidCol(pal::c(COL_PUSH)), { SLAB_SIDE_THICK, h }, true));
            if (currentPhase != PhaseType::VOID)
                addWarning(fromLeft ? 2 : 3, cy, h, pal::c(COL_PUSH), tele);
        }
        break;
    }
                 // ── Toxic zones (BLIGHT) – random zones that hurt over time ───────────
    case PAT_TOXIC_ZONES: {
        // Keep roughly 40-50% of the arena covered; ~40% of new zones land on top of the player
        float covered = 0.f;
        for (auto& z : dotZones)
            if (!z.isDead()) covered += z.shape.getSize().x * z.shape.getSize().y;
        float cov = covered / (bw * bh);
        int n = (cov < TOXIC_COVER_LOW) ? TOXIC_NEW_LOW : (cov < TOXIC_COVER_MID) ? TOXIC_NEW_MID : (cov < TOXIC_COVER_HIGH) ? TOXIC_NEW_HIGH : 0;
        for (int i = 0; i < n && dotZones.size() < TOXIC_MAX_ZONES; ++i) {
            float w = TOXIC_MIN_W + static_cast<float>(prand() % TOXIC_W_VAR);
            float h = TOXIC_MIN_H + static_cast<float>(prand() % TOXIC_H_VAR);
            float dur = TOXIC_MIN_TIME + static_cast<float>(prand() % TOXIC_TIME_VAR);   // toxic zones linger
            bool targeted = (prand() % 100 < TOXIC_TARGETED_PERCENT);
            for (int tries = 0; tries < 40; ++tries) {
                float zx, zy;
                if (targeted && tries < 14) {                    // on / right next to the player
                    float j = 6.f + static_cast<float>(tries) * 2.f;
                    zx = pp.x - w * .5f + (static_cast<float>(prand() % 2001) / 1000.f - 1.f) * j;
                    zy = pp.y - h * .5f + (static_cast<float>(prand() % 2001) / 1000.f - 1.f) * j;
                    zx = std::clamp(zx, bx, bx + bw - w);
                    zy = std::clamp(zy, by, by + bh - h);
                }
                else {
                    zx = bx + static_cast<float>(prand() % std::max(1, static_cast<int>(bw - w)));
                    zy = by + static_cast<float>(prand() % std::max(1, static_cast<int>(bh - h)));
                }
                sf::FloatRect cand(sf::Vector2f(zx - TOXIC_LANE, zy - TOXIC_LANE), sf::Vector2f(w + 2.f * TOXIC_LANE, h + 2.f * TOXIC_LANE));   // free lanes between zones
                bool overlap = false;
                for (auto& z : dotZones)
                    if (z.shape.getGlobalBounds().findIntersection(cand)) { overlap = true; break; }
                if (overlap) continue;
                dotZones.push_back(DotZone(sf::Vector2f(zx, zy), sf::Vector2f(w, h), dur, TOXIC_ACTIVATE_DELAY));
                addWarning(0, zx + w * .5f, w * .9f, COL_SLOW, TOXIC_WARN_TIME);
                addWarning(1, zx + w * .5f, w * .9f, COL_SLOW, TOXIC_WARN_TIME);
                addWarning(2, zy + h * .5f, h * .9f, COL_SLOW, TOXIC_WARN_TIME);
                addWarning(3, zy + h * .5f, h * .9f, COL_SLOW, TOXIC_WARN_TIME);
                break;
            }
        }
        if (prand() % 100 < TOXIC_SLOWZONE_PERCENT) spawnSlowZone();   // slow zones also appear at random in BLIGHT
        break;
    }
                        // ── Echo shots (ECHO) – single shots from any side, aimed at you ──
    case PAT_ECHO_SHOTS: {
        int shots = ECHO_SHOTS_PER_VOLLEY;   // always a pair
        for (int i = 0; i < shots; ++i) {
            sf::Vector2f target = pp;
            int side = prand() % 4;
            sf::Vector2f sp;
            float wc;
            if (side == 0) { wc = bx + static_cast<float>(prand() % static_cast<int>(bw)); sp = { wc, -ECHO_OFFSCREEN }; }
            else if (side == 1) { wc = bx + static_cast<float>(prand() % static_cast<int>(bw)); sp = { wc, static_cast<float>(LH) + ECHO_OFFSCREEN }; }
            else if (side == 2) { wc = by + static_cast<float>(prand() % static_cast<int>(bh)); sp = { -ECHO_OFFSCREEN, wc }; }
            else { wc = by + static_cast<float>(prand() % static_cast<int>(bh)); sp = { static_cast<float>(LW) + ECHO_OFFSCREEN, wc }; }
            attacks.push_back(Attack(sp, aim(nrm(target - sp)) * spd, voidCol(pal::c(COL_PLAIN)),
                BULLET_SMALL, false, false, tele, -1.f, bDmg));
            addWarning(side, wc, ECHO_WARN_SPAN, pal::c(COL_PLAIN), tele);
        }
        break;
    }
                       // ── Box split – a wall cuts the arena in half (not in any phase yet) ───
    case PAT_BOX_SPLIT: {
        spawnBoxSplit();
        break;
    }
                      // ── Aimed laser (STORM) – locks onto where you are standing ────────────
    case PAT_AIMED_LASER: {
        spawnAimedLaser();
        break;
    }
                        // ── Tide wave (TIDE) – a wall with a wavy front, one gap, from any side ──
    case PAT_TIDE_WAVE: {
        const int   side = prand() % 4;                    // 0 top, 1 bottom, 2 left, 3 right (the warning numbering)
        const bool  sideways = (side >= 2);                // left / right: the wall moves horizontally
        const float span = sideways ? bh : bw;
        const float origin = sideways ? by : bx;
        const float gapW = (sideways ? RAIN_GAP_H : RAIN_GAP_W) * 1.15f;
        const float gap0 = origin + static_cast<float>(prand() % std::max(1, static_cast<int>(span - gapW)));
        const float AMP = 70.f;                            // how far the front bulges
        const float k = 0.035f + 0.01f * static_cast<float>(prand() % 4);
        const float ph = static_cast<float>(prand() % 628) / 100.f;
        const float v = spd * RAIN_SPEED_MUL;
        for (float c = origin; c < origin + span; c += RAIN_SPACING) {
            if (c >= gap0 && c <= gap0 + gapW) continue;
            const float off = AMP * (0.5f + 0.5f * std::sin(ph + (c - origin) * k));   // later start = a wave in the front
            sf::Vector2f pos, vel;
            if (side == 0) { pos = { c, -RAIN_OFFSCREEN - off };                  vel = { 0.f, v }; }
            else if (side == 1) { pos = { c, static_cast<float>(LH) + RAIN_OFFSCREEN + off }; vel = { 0.f, -v }; }
            else if (side == 2) { pos = { -RAIN_OFFSCREEN - off, c };                  vel = { v, 0.f }; }
            else { pos = { static_cast<float>(LW) + RAIN_OFFSCREEN + off, c }; vel = { -v, 0.f }; }
            attacks.push_back(Attack(pos, vel, voidCol(COL_DECEL), BULLET_SMALL, false, false, tele, -1.f, bDmg));
        }
        if (currentPhase != PhaseType::VOID)
            addWarning(side, origin + span * .5f, span * WARN_SPAN_WIDE, COL_DECEL, tele);
        break;
    }
                      // ── Ripples (TIDE) – three rings, one after another, from one point ───
    case PAT_TIDE_RIPPLE: {
        float rx = bx + RANDOM_RADIAL_MARGIN + prand() % (int)(bw - 2.f * RANDOM_RADIAL_MARGIN);
        float ry = by + RANDOM_RADIAL_MARGIN + prand() % (int)(bh - 2.f * RANDOM_RADIAL_MARGIN);
        const int   RINGS = 3, N = 12;
        const float STEP = 360.f / N;
        const float spin = static_cast<float>(prand() % 360);
        for (int r = 0; r < RINGS; ++r) {
            const float t = tele + r * 0.45f;                           // each ring leaves a little later
            const float off = spin + ((r % 2) ? STEP * 0.5f : 0.f);    // odd rings sit between the gaps of the last one
            for (int i = 0; i < N; ++i) {
                float a = (off + i * STEP) * DEG2RAD;
                attacks.push_back(Attack({ rx, ry }, { std::cos(a) * spd * 0.65f, std::sin(a) * spd * 0.65f },
                    voidCol(COL_DECEL), BULLET_SMALL, false, false, t, -1.f, bDmg));
            }
        }
        if (currentPhase != PhaseType::VOID) {
            addWarning(0, rx, 24.f, COL_DECEL, tele);
            addWarning(1, rx, 24.f, COL_DECEL, tele);
            addWarning(2, ry, 24.f, COL_DECEL, tele);
            addWarning(3, ry, 24.f, COL_DECEL, tele);
        }
        break;
    }
                        // ── Roots (ROOT) – thin roots creep in from one edge, stop and linger ──
    case PAT_ROOT_GROW: {
        const int   side = prand() % 4;                    // 0 top, 1 bottom, 2 left, 3 right
        const bool  sideways = (side >= 2);
        int k; float w, gap;
        lanes(sideways ? bh : bw, sideways ? LANES_ROWS : LANES_COLUMNS, k, w, gap);
        const float origin = sideways ? by : bx;
        const float THICK = std::min(w, 20.f);
        const float LEN = 170.f;                           // body length; the tip is what reaches into the arena
        const float v0 = spd * 0.9f;
        for (int i = 0; i < k; ++i) {
            const float c = origin + gap + w * .5f + i * (w + gap);
            const float depth = (sideways ? bw : bh) * (0.35f + 0.1f * static_cast<float>(prand() % 5));   // 35-75 % across
            const float travel = depth + 4.f;
            const float decel = -(v0 * v0) / (2.f * travel);          // slows to a stop exactly at `depth`
            const float life = 2.f * travel / v0 + 3.5f;              // moving time + 3.5 s of lingering
            const float t = tele + i * 0.15f;                         // a little stagger, so they grow one by one
            sf::Vector2f pos, vel, sz;
            if (side == 0) { pos = { c, by - 4.f - LEN * .5f };            vel = { 0.f, v0 };  sz = { THICK, LEN }; }
            else if (side == 1) { pos = { c, by + bh + 4.f + LEN * .5f };      vel = { 0.f, -v0 }; sz = { THICK, LEN }; }
            else if (side == 2) { pos = { bx - 4.f - LEN * .5f, c };            vel = { v0, 0.f };  sz = { LEN, THICK }; }
            else { pos = { bx + bw + 4.f + LEN * .5f, c };      vel = { -v0, 0.f }; sz = { LEN, THICK }; }
            attacks.push_back(Attack(pos, vel, voidCol(pal::c(COL_PLAIN)), sz, false, false, t, life, bDmg,
                /*accel=*/decel, /*minSpd=*/0.f, /*maxSpd=*/v0));
            if (currentPhase != PhaseType::VOID)
                addWarning(side, c, std::max(THICK, w * 0.6f), pal::c(COL_PLAIN), t);
        }
        break;
    }
                      // ── Spores (ROOT) – a burst that slows to a stop and lingers as a field ──
    case PAT_SPORES: {
        float rx = bx + RANDOM_RADIAL_MARGIN + prand() % (int)(bw - 2.f * RANDOM_RADIAL_MARGIN);
        float ry = by + RANDOM_RADIAL_MARGIN + prand() % (int)(bh - 2.f * RANDOM_RADIAL_MARGIN);
        const int n = 10 + prand() % 5;
        const float jitter = static_cast<float>(prand() % 360);
        for (int i = 0; i < n; ++i) {
            const float a = (jitter + i * (360.f / n)) * DEG2RAD;
            const float v0 = spd * (0.7f + 0.12f * static_cast<float>(prand() % 6));
            const float stopAt = 60.f + static_cast<float>(prand() % 100);   // each spore stops at its own distance
            const float decel = -(v0 * v0) / (2.f * stopAt);
            const float life = 2.f * stopAt / v0 + 3.f + 0.1f * static_cast<float>(prand() % 10);
            attacks.push_back(Attack({ rx, ry }, { std::cos(a) * v0, std::sin(a) * v0 }, voidCol(pal::c(COL_PLAIN)),
                BULLET_MEDIUM, false, false, tele, life, bDmg,
                /*accel=*/decel, /*minSpd=*/0.f, /*maxSpd=*/v0));
        }
        if (currentPhase != PhaseType::VOID) {
            addWarning(0, rx, BURST_WARN_SPAN, pal::c(COL_PLAIN), tele);
            addWarning(1, rx, BURST_WARN_SPAN, pal::c(COL_PLAIN), tele);
            addWarning(2, ry, BURST_WARN_SPAN, pal::c(COL_PLAIN), tele);
            addWarning(3, ry, BURST_WARN_SPAN, pal::c(COL_PLAIN), tele);
        }
        break;
    }
    }

    // Hard speed limit: no attack spawned this call may move faster than MAX_SPD,
    // whatever multiplier its pattern uses.
    for (std::size_t i = firstNew; i < attacks.size(); ++i) {
        Attack& a = attacks[i];
        float v = std::sqrt(a.vel.x * a.vel.x + a.vel.y * a.vel.y);
        if (v > MAX_SPD) a.vel = a.vel / v * MAX_SPD;
        if (a.isPushing) a.vel *= PUSH_SPEED_MUL;
        a.maxSpeed = std::min(a.maxSpeed, MAX_SPD);
    }
}