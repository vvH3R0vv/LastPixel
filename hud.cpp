// hud.cpp - everything drawn: arena, entities, HUD, upgrade screen, draft, death sequence
#include "game_internal.h"

// Level dots: a BIG dot is a level you have, a small dot is one you don't (same look everywhere)
static void drawLevelDots(sf::RenderWindow& win, sf::Vector2f pos, int cap, int lvl, sf::Color col, float s = 1.f) {
    for (int d = 0; d < cap; ++d) {
        bool on = d < lvl;
        float r = (on ? 2.6f : 1.0f) * s;
        sf::CircleShape dot(r, 14);
        dot.setOrigin(sf::Vector2f(r, r));
        dot.setPosition(sf::Vector2f(pos.x + (static_cast<float>(d) * 7.f + 3.5f) * s, pos.y));
        dot.setFillColor(on ? col : sf::Color(col.r, col.g, col.b, 150));
        win.draw(dot);
    }
}

// ". . ."  ->  "o . ."  : current level, an arrow, the level after picking (add = 0: just the current level)
static void drawLevelPreview(sf::RenderWindow& win, sf::Vector2f pos, int cap, int lvl, int add, sf::Color col, float s = 1.f) {
    drawLevelDots(win, pos, cap, lvl, col, s);
    if (add <= 0) return;
    float x = pos.x + static_cast<float>(cap) * 7.f * s + 3.f * s;
    sf::RectangleShape shaft(sf::Vector2f(6.f * s, 1.2f * s));
    shaft.setPosition(sf::Vector2f(x, pos.y - 0.6f * s));
    shaft.setFillColor(col);
    win.draw(shaft);
    sf::ConvexShape head(3);
    head.setPoint(0, sf::Vector2f(x + 6.f * s, pos.y - 2.3f * s));
    head.setPoint(1, sf::Vector2f(x + 6.f * s, pos.y + 2.3f * s));
    head.setPoint(2, sf::Vector2f(x + 9.5f * s, pos.y));
    head.setFillColor(col);
    win.draw(head);
    drawLevelDots(win, sf::Vector2f(x + 12.f * s, pos.y), cap, std::min(cap, lvl + add), col, s);
}

// Replaces the [E]/[Q]/[R]/[F]/[C] hints in upgrade text with the player's real keys.
static std::string cardText(const char* raw) {
    struct M { const char* tok; Act a; };
    static const M map[] = { { "[E]", Act::ACTIVE }, { "[Q]", Act::ACTIVE }, { "[R]", Act::ACTIVE },
                             { "[F]", Act::ACTIVE }, { "[C]", Act::ACTIVE }, { "[V]", Act::ACTIVE }, { "[X]", Act::ACTIVE } };
    std::string s = raw;
    for (const M& m : map) {
        std::size_t p = s.find(m.tok);
        if (p != std::string::npos) s.replace(p, 3, "[" + keys::keyName(keys::get(m.a)) + "]");
    }
    return s;
}

// ── The active ability's recharge state, for the bar above the HP bar ─────────
struct ActiveBar {
    bool  has = false, ready = false, running = false;
    float frac = 0.f;      // 0..1 fill (charging up, or draining while the ability runs)
    float left = 0.f;      // seconds of cooldown left
    std::string name, note;
    sf::Color col = pal::WHITE();
};
static ActiveBar activeBarOf(const Game& g) {
    ActiveBar a;
    for (const UpgradeID id : DRAFT_ACTIVES) {
        const int idx = static_cast<int>(id), lvl = g.upgradeCounts[idx];
        if (lvl <= 0) continue;
        const int ti = std::min(lvl - 1, 2);
        a.has = true; a.name = UPGRADE_DEFS[idx].name;
        auto cooldown = [&](float left, float total, sf::Color c) {
            a.col = c; a.left = std::max(0.f, left);
            a.ready = left <= 0.f; a.frac = a.ready ? 1.f : 1.f - left / total;
            };
        auto running = [&](float timeLeft, float total, sf::Color c) {
            a.col = c; a.running = true; a.frac = std::clamp(timeLeft / total, 0.f, 1.f);
            };
        switch (id) {
        case UpgradeID::DODGE_ROLL:  if (g.dodgeActive) running(g.dodgeTimer, DODGE_TIME, pal::GREEN()); else cooldown(g.dodgeCooldown, DODGE_COOLS[ti], pal::GREEN()); break;
        case UpgradeID::PHASE_STEP:  cooldown(g.phaseStepCooldown, STEP_COOLS[ti], pal::PURPLE()); if (a.ready && gStepPlaced) a.note = "RECALL"; break;
        case UpgradeID::BULLET_TIME: if (g.bulletTimeActive) running(g.bulletTimeTimer, BT_DURATIONS[ti], pal::BLUE()); else cooldown(g.bulletTimeCooldown, BT_COOLS[ti], pal::BLUE()); break;
        case UpgradeID::SACRIFICE:   a.col = pal::RED(); a.ready = g.player.maxHp > SACRIFICE_HP_COST; a.frac = a.ready ? 1.f : 0.f; break;
        case UpgradeID::CLEAR:       cooldown(gClearCd, CLEAR_CDS[ti], pal::WHITE()); break;
        case UpgradeID::MIRROR:      if (gMirrorTimer > 0.f) running(gMirrorTimer, MIRROR_DUR[ti], pal::CYAN()); else cooldown(gMirrorCd, MIRROR_CDS[ti], pal::CYAN()); break;
        case UpgradeID::STIM:        if (g.stimTimer > 0.f) running(g.stimTimer, STIM_DUR[ti], pal::c(255, 170, 60)); else cooldown(g.stimCd, STIM_CDS[ti], pal::c(255, 170, 60)); break;
        case UpgradeID::VANISH:      if (gVanishTimer > 0.f) running(gVanishTimer, VANISH_DUR[ti], pal::PALE()); else cooldown(gVanishCd, VANISH_CDS[ti], pal::PURPLE()); break;
        case UpgradeID::ABSORB:      if (gAbsorbArmed) { running(1.f, 1.f, pal::GREEN()); a.note = "ARMED"; }
                              else cooldown(gAbsorbCd, ABSORB_COOLS[ti], pal::GREEN()); break;
        default: a.has = false; continue;
        }
        break;   // one active ability per run
    }
    return a;
}

// ── Draw ──────────────────────────────────────────────────────────────────────

void Game::draw(sf::RenderWindow& win, sf::View gameView) {
    if (attract) {   // demo behind the menu: draw the arena much closer so it fills the background
        gameView.setCenter(box.position + box.size * 0.5f);
        gameView.zoom(ATTRACT_ZOOM);
    }
    sf::View shaken = gameView;
    if (shakeTimer > 0.f) {
        shaken.move(sf::Vector2f(
            (float)(rand() % 200 - 100) / 100.f * shakeIntensity,
            (float)(rand() % 200 - 100) / 100.f * shakeIntensity));
    }
    win.setView(shaken);

    // ── Upgrade screen: opaque; all levelling happens here ─────────────────────
    if (isUpgradeScreen) {
        sf::RectangleShape full(sf::Vector2f(static_cast<float>(LW), static_cast<float>(LH)));
        full.setFillColor(pal::c(8, 8, 18, 255));
        win.draw(full);
        if (fontLoaded) {
            const float W = static_cast<float>(LW);
            const sf::Color GOLDC(pal::c(255, 210, 60)), DIMC(pal::c(130, 130, 155)), GREYC(pal::c(90, 90, 100));
            auto T = [&](const std::string& str, float x, float y, float px, sf::Color col, int align = 0) {
                ui::text(win, font, str, x, y, px, col, align);
                };
            const bool canPick = isChoosing && pendingUpgradeCount > 0;
            T("UPGRADES", W * 0.5f, 8.f, 20.f, pal::c(235, 235, 245), 1);
            T(canPick ? "LEVEL-UPS READY: " + std::to_string(pendingUpgradeCount) + "  -  pick one"
                : "no level-up ready - view only  (" + std::to_string(static_cast<int>(std::clamp(charge, 0.f, 99.f))) + "% to next)",
                W * 0.5f, 32.f, canPick ? 12.f : 9.f, canPick ? GOLDC : DIMC, 1);

            std::vector<UpgradeID> items = upgradeScreenItems();
            std::vector<sf::FloatRect> rects = getUpgradeScreenRects();
            int newN = upgradeScreenNewCount();
            int cur = std::clamp(upgradeCursor, 0, std::max(0, static_cast<int>(items.size()) - 1));

            for (int i = 0; i < static_cast<int>(rects.size()); ++i) {
                UpgradeID id = items[i];
                int idx = static_cast<int>(id);
                int lvl = upgradeCounts[idx];
                int cap = UPGRADE_DEFS[idx].cap;
                bool isNewItem = i < newN;
                bool maxed = cap > 0 && lvl >= cap;
                bool dbl = canPick && gPowerArmed && powerDoubles(upgradeCounts, id);
                sf::Color edge = maxed ? GREYC : (isNewItem ? GOLDC : pal::c(110, 160, 255));

                sf::RectangleShape card(rects[i].size);
                card.setPosition(rects[i].position);
                card.setFillColor(sf::Color(edge.r / 6, edge.g / 6, edge.b / 6, 255));
                card.setOutlineColor(i == cur ? pal::WHITE() : edge);
                card.setOutlineThickness(i == cur ? 3.f : 1.5f);
                win.draw(card);

                const float cx = rects[i].position.x, cy = rects[i].position.y;
                drawIcon(win, id, sf::Vector2f(cx + 5.f, cy + 5.f), 18.f, maxed ? GREYC : iconColor(id));
                T(UPGRADE_DEFS[idx].name, cx + 27.f, cy + 7.f, 8.f, maxed ? GREYC : pal::c(235, 235, 245));
                if (cap == 0) T("FREE", cx + 5.f, cy + rects[i].size.y - 14.f, 8.f, GOLDC);
                else drawLevelPreview(win, sf::Vector2f(cx + 8.f, cy + rects[i].size.y - 9.f), cap, lvl,
                    (maxed || !canPick || !isNewItem) ? 0 : (dbl ? 2 : 1), maxed ? GREYC : GOLDC, 0.95f);
                if (isNewItem && !maxed && lvl == 0) T("NEW", cx + rects[i].size.x - 5.f, cy + rects[i].size.y - 14.f, 7.f, GOLDC, 2);
            }

            if (items.empty())
                T("no upgrades yet - collect orbs to charge up", W * 0.5f, 150.f, 10.f, DIMC, 1);
            if (!items.empty()) {   // details of the selected upgrade: the exact numbers
                UpgradeID id = items[cur];
                int idx = static_cast<int>(id);
                int lvl = upgradeCounts[idx];
                int cap = UPGRADE_DEFS[idx].cap;
                bool maxed = cap > 0 && lvl >= cap;
                bool dbl = canPick && gPowerArmed && powerDoubles(upgradeCounts, id);
                sf::RectangleShape sep(sf::Vector2f(W - 48.f, 1.f));
                sep.setPosition(sf::Vector2f(24.f, UPSCREEN_DETAIL_Y));
                sep.setFillColor(pal::c(255, 255, 255, 40));
                win.draw(sep);
                T(UPGRADE_DEFS[idx].name, 24.f, 345.f, 11.f, pal::c(235, 235, 245));
                std::string lv;
                if (cap == 0) lv = "repeatable";
                else if (maxed) lv = "MAX  " + std::to_string(lvl) + " / " + std::to_string(cap);
                else lv = "level " + std::to_string(lvl) + "  ->  " + std::to_string(std::min(cap, lvl + (dbl ? 2 : 1))) + " / " + std::to_string(cap)
                    + (dbl ? "  (x2 Power Draw)" : "");
                T(lv, W - 24.f, 347.f, 9.f, maxed ? GREYC : GOLDC, 2);
                std::vector<std::string> lines = upgradeChangeLines(id, lvl, cap);
                if (lines.empty()) lines.push_back(cardText(UPGRADE_DEFS[idx].line2));
                for (int li = 0; li < static_cast<int>(lines.size()) && li < 3; ++li)
                    T(lines[li], 24.f, 360.f + li * 10.f, 8.f, li == 0 ? pal::c(235, 235, 245) : DIMC);
            }
            T("ARROWS - move     ENTER / click - pick     ESC or [" + keys::keyName(keys::get(Act::UPGRADES)) + "] - close",
                W * 0.5f, UPSCREEN_HINT_Y, 8.f, DIMC, 1);
        }
        return;
    }

    // ── Pre-game draft: a blank void, the player, and six cards ───────────────
    if (isDrafting) {
        if (fontLoaded) {
            const float W = static_cast<float>(LW);
            auto T = [&](const std::string& str, float x, float y, float px, sf::Color col, int align = 0) {
                ui::text(win, font, str, x, y, px, col, align);
                };
            static const sf::Color DRAFT_COL[6] = {
                { 50, 200, 80 }, { 50, 110, 220 }, { 180, 60, 220 },
                { 255, 150, 30 }, { 0, 210, 255 }, { 255, 80, 160 }
            };

            if (draftStage == 0) {
                T("CHOOSE YOUR ACTIVE ABILITY", W * 0.5f, 22.f, 22.f, pal::c(235, 235, 245), 1);
                T("ONE FOR THIS RUN - more can be levelled later", W * 0.5f, 54.f, 9.f, pal::c(255, 210, 60), 1);
            }
            else {
                T("CHOOSE 2 UPGRADES", W * 0.5f, 22.f, 24.f, pal::c(235, 235, 245), 1);
                T(std::to_string(draftPicksLeft) + (draftPicksLeft == 1 ? " PICK LEFT" : " PICKS LEFT"),
                    W * 0.5f, 56.f, 10.f, pal::c(255, 210, 60), 1);
            }

            auto rects = getDraftCardRects();
            for (int i = 0; i < draftCardCount(); ++i) {
                UpgradeID did = (draftStage == 0) ? DRAFT_ACTIVES[i] : draftChoices[i];
                int idx = static_cast<int>(did);
                int cap = UPGRADE_DEFS[idx].cap;
                bool taken = (draftStage == 0) ? false : draftTaken[i];
                sf::Color c = taken ? pal::c(80, 80, 90) : DRAFT_COL[i % 6];

                sf::RectangleShape card(rects[i].size);
                card.setPosition(rects[i].position);
                card.setFillColor(sf::Color(c.r / 4, c.g / 4, c.b / 4, 235));
                card.setOutlineColor(c);
                card.setOutlineThickness(2.f);
                win.draw(card);

                const float cx = rects[i].position.x, cy = rects[i].position.y;
                T(UPGRADE_DEFS[idx].name, cx + 8.f, cy + 6.f, 12.f, c);
                drawIcon(win, did, sf::Vector2f(cx + rects[i].size.x - 32.f, cy + 7.f), 22.f,
                    taken ? pal::c(90, 90, 100) : iconColor(did));
                if (!taken && gPowerArmed && powerDoubles(upgradeCounts, did))
                    T("x2", cx + rects[i].size.x - 26.f, cy + 54.f, 11.f, pal::c(255, 200, 60));
                T(cardText(UPGRADE_DEFS[idx].line2), cx + 8.f, cy + 24.f, 8.f,
                    taken ? pal::c(90, 90, 100) : pal::c(200, 200, 200));
                if (cap == 0) T("FREE", cx + 8.f, cy + 42.f, 9.f, taken ? pal::c(90, 90, 100) : pal::c(255, 200, 60));
                else {
                    int addLv = (!taken && gPowerArmed && powerDoubles(upgradeCounts, did)) ? 2 : 1;
                    drawLevelPreview(win, sf::Vector2f(cx + 10.f, cy + 47.f), cap, taken ? 1 : 0, taken ? 0 : addLv,
                        taken ? pal::c(90, 90, 100) : pal::c(255, 200, 60), 1.3f);
                }
                T(taken ? "TAKEN" : "[" + std::to_string(i + 1) + "]", cx + 8.f, cy + 57.f, 9.f,
                    taken ? pal::c(255, 200, 60) : pal::c(255, 255, 255, 180));
            }

            T(draftStage == 0 ? "press 1-7 or click a card" : "press 1-6 or click a card", W * 0.5f, 372.f, 8.f, pal::c(110, 110, 130), 1);
        }

        // The player, alone in the void
        sf::RectangleShape halo(sf::Vector2f(22.f, 22.f));
        halo.setPosition(sf::Vector2f(static_cast<float>(LW) * 0.5f - 11.f, 322.f));
        halo.setFillColor(sf::Color::Transparent);
        halo.setOutlineColor(pal::c(255, 80, 200, 60));
        halo.setOutlineThickness(1.f);
        win.draw(halo);
        sf::RectangleShape me(sf::Vector2f(10.f, 10.f));
        me.setPosition(sf::Vector2f(static_cast<float>(LW) * 0.5f - 5.f, 328.f));
        me.setFillColor(pal::c(255, 80, 200));
        win.draw(me);
        return;
    }

    // ── Outer background: a very dark wash of the phase colour (it eases over when the phase changes) ──
    {
        static float bgR = 0.f, bgG = 0.f, bgB = 0.f;
        static sf::Clock bgClock;
        const float bdt = std::min(bgClock.restart().asSeconds(), 0.1f);
        const float ease = 1.f - std::exp(-3.f * bdt);
        const float STRENGTH = 0.09f;                       // how much of the phase colour shows: keep it slight
        const sf::Color tc = phaseColor();
        bgR += (tc.r * STRENGTH - bgR) * ease;
        bgG += (tc.g * STRENGTH - bgG) * ease;
        bgB += (tc.b * STRENGTH - bgB) * ease;
        sf::RectangleShape wash(sf::Vector2f(8000.f, 8000.f));   // far larger than the view: also fills any letterbox
        wash.setPosition(sf::Vector2f(-4000.f, -4000.f));
        wash.setFillColor(sf::Color(static_cast<uint8_t>(bgR + 0.5f), static_cast<uint8_t>(bgG + 0.5f), static_cast<uint8_t>(bgB + 0.5f)));
        win.draw(wash);
        // the arena itself stays black, so shots read the same in every phase
        const sf::FloatRect inner = (gSplitTimer > 0.f) ? NORMAL_BOX : box;
        sf::RectangleShape arena(inner.size);
        arena.setPosition(inner.position);
        arena.setFillColor(sf::Color::Black);
        win.draw(arena);
    }

    // ── Charge bar ────────────────────────────────────────────────────────────
    if (!attract && !classic) {
        const float cp = gChargePulse;                       // pulses after an orb pickup
        const float bw = (float)LW * (charge / 100.f);
        if (cp > 0.f) {
            sf::RectangleShape glow(sf::Vector2f(bw, 8.f + 9.f * cp));
            glow.setFillColor(sf::Color(255, 240, 140, static_cast<uint8_t>(90.f * cp)));
            win.draw(glow);
        }
        sf::RectangleShape bar(sf::Vector2f(bw, 8.f + 3.f * cp));
        bar.setFillColor(sf::Color(255, 255, static_cast<uint8_t>(255.f * cp)));
        win.draw(bar);
    }

    // ── Phase outer border ────────────────────────────────────────────────────
    const float OUTER_PAD = 20.f;
    const float OUTER_PAD2 = 32.f;
    sf::Color   pCol = phaseColor();

    sf::RectangleShape phaseRing(box.size + sf::Vector2f(OUTER_PAD * 2.f, OUTER_PAD * 2.f));
    phaseRing.setPosition(box.position - sf::Vector2f(OUTER_PAD, OUTER_PAD));
    phaseRing.setFillColor(sf::Color::Transparent);

    sf::RectangleShape phaseRing2(box.size + sf::Vector2f(OUTER_PAD2 * 2.f, OUTER_PAD2 * 2.f));
    phaseRing2.setPosition(box.position - sf::Vector2f(OUTER_PAD2, OUTER_PAD2));
    phaseRing2.setFillColor(sf::Color::Transparent);

    if (phaseChanging) {
        bool    on = (static_cast<int>(phaseTransition * 10) % 2 == 0);
        uint8_t a = on ? 255 : 30;
        phaseRing.setOutlineColor(sf::Color(pCol.r, pCol.g, pCol.b, a));
        phaseRing.setOutlineThickness(7.f);
        phaseRing2.setOutlineColor(sf::Color(pCol.r, pCol.g, pCol.b, on ? 120 : 0));
        phaseRing2.setOutlineThickness(4.f);
    }
    else {
        float pulse = std::sin(phaseFlash * 2.5f) * 0.35f + 0.65f;
        float pulse2 = std::sin(phaseFlash * 2.5f + 1.0f) * 0.25f + 0.35f;
        phaseRing.setOutlineColor(sf::Color(pCol.r, pCol.g, pCol.b,
            static_cast<uint8_t>(180.f * pulse)));
        phaseRing.setOutlineThickness(5.f);
        phaseRing2.setOutlineColor(sf::Color(pCol.r, pCol.g, pCol.b,
            static_cast<uint8_t>(90.f * pulse2)));
        phaseRing2.setOutlineThickness(3.f);
    }
    win.draw(phaseRing2);
    win.draw(phaseRing);

    // ── Arena border ──────────────────────────────────────────────────────────
    // the arena edge carries the phase colour (white pulled ~55% toward it)
    sf::Color borderCol(static_cast<uint8_t>(255 + (pCol.r - 255) * 0.55f),
        static_cast<uint8_t>(255 + (pCol.g - 255) * 0.55f),
        static_cast<uint8_t>(255 + (pCol.b - 255) * 0.55f));
    if (shrinkTelegraph > 0.f)
        borderCol = ((int)(shrinkTelegraph * 10) % 2 == 0)
        ? pal::c(255, 55, 55) : pal::c(255, 210, 210);
    else if (isShrunk)
        borderCol = (currentPhase == PhaseType::ECHO) ? pal::c(255, 80, 200) : pal::c(255, 155, 40);

    sf::RectangleShape border(box.size);
    border.setPosition(box.position);
    border.setFillColor(sf::Color::Transparent);
    border.setOutlineColor(borderCol);
    border.setOutlineThickness(3.f);
    win.draw(border);

    if (gPhaseArrive > 0.f) {   // a new phase just started: its colour flashes along the arena edge
        const float f = gPhaseArrive;                              // 1 -> 0
        sf::RectangleShape fl(box.size);
        fl.setPosition(box.position);
        fl.setFillColor(sf::Color::Transparent);
        fl.setOutlineColor(sf::Color(pCol.r, pCol.g, pCol.b, static_cast<uint8_t>(255.f * f)));
        fl.setOutlineThickness(3.f + 6.f * f);
        win.draw(fl);
        // a bright comet runs once around the border
        const float bw2 = box.size.x, bh2 = box.size.y, perim = 2.f * (bw2 + bh2);
        const float lap = std::min(1.f, (1.f - f) / 0.6f);
        const float head = lap * perim;
        for (int k = 0; k < 18; ++k) {
            float s = head - k * 9.f;
            if (s < 0.f) break;
            sf::Vector2f pt;
            if (s < bw2)                pt = { box.position.x + s, box.position.y };
            else if (s < bw2 + bh2)     pt = { box.position.x + bw2, box.position.y + (s - bw2) };
            else if (s < 2.f * bw2 + bh2) pt = { box.position.x + bw2 - (s - bw2 - bh2), box.position.y + bh2 };
            else                        pt = { box.position.x, box.position.y + bh2 - (s - 2.f * bw2 - bh2) };
            float a = (1.f - k / 18.f) * std::min(1.f, f * 3.f);
            sf::RectangleShape dot(sf::Vector2f(9.f - k * 0.3f, 9.f - k * 0.3f));
            dot.setOrigin(dot.getSize() * 0.5f);
            dot.setPosition(pt);
            dot.setFillColor(sf::Color(static_cast<uint8_t>(pCol.r + (255 - pCol.r) * 0.6f),
                static_cast<uint8_t>(pCol.g + (255 - pCol.g) * 0.6f),
                static_cast<uint8_t>(pCol.b + (255 - pCol.b) * 0.6f), static_cast<uint8_t>(255.f * a)));
            win.draw(dot);
        }
    }

    if (gSplitTimer > 0.f) {   // the sealed-off half stays dark; the new wall is drawn like the arena edge
        const sf::FloatRect full = NORMAL_BOX;
        sf::Vector2f os, op;
        if (box.size.x < full.size.x - 1.f) {
            os = sf::Vector2f(full.size.x - box.size.x, full.size.y);
            op = (box.position.x > full.position.x + 1.f) ? full.position
                : sf::Vector2f(box.position.x + box.size.x, full.position.y);
        }
        else {
            os = sf::Vector2f(full.size.x, full.size.y - box.size.y);
            op = (box.position.y > full.position.y + 1.f) ? full.position
                : sf::Vector2f(full.position.x, box.position.y + box.size.y);
        }
        sf::RectangleShape dead(os);
        dead.setPosition(op);
        dead.setFillColor(pal::c(10, 10, 16, 215));
        dead.setOutlineColor(pal::c(255, 255, 255, 70));
        dead.setOutlineThickness(1.f);
        win.draw(dead);
    }

    for (auto& w : warnings) w.draw(win);

    // ── Splitter path telegraphs: dashes flow along the direction of travel ───
    for (auto& p : pathTeles) {
        sf::Vector2f d = p.b - p.a;
        float len = std::sqrt(d.x * d.x + d.y * d.y);
        if (len < 1.f) continue;
        sf::Vector2f u = d / len;
        float ang = std::atan2(u.y, u.x) * 180.f / 3.14159265f;
        float fade = std::min(1.f, p.timer / 0.3f);
        const float DASH = 7.f, PERIOD = 12.f;
        float off = std::fmod(phaseFlash * 36.f, PERIOD);
        for (float s0 = off - PERIOD; s0 < len; s0 += PERIOD) {
            float a0 = std::max(0.f, s0), a1 = std::min(len, s0 + DASH);
            if (a1 <= a0) continue;
            sf::RectangleShape dash(sf::Vector2f(a1 - a0, 2.f));
            dash.setOrigin(sf::Vector2f(0.f, 1.f));
            dash.setPosition(p.a + u * a0);
            dash.setRotation(sf::degrees(ang));
            dash.setFillColor(sf::Color(p.col.r, p.col.g, p.col.b, static_cast<uint8_t>(170.f * fade)));
            win.draw(dash);
        }
        if (p.marker) {
            sf::RectangleShape m(sf::Vector2f(8.f, 8.f));
            m.setOrigin(sf::Vector2f(4.f, 4.f));
            m.setPosition(p.b);
            m.setFillColor(sf::Color::Transparent);
            m.setOutlineColor(sf::Color(p.col.r, p.col.g, p.col.b, static_cast<uint8_t>(220.f * fade)));
            m.setOutlineThickness(1.5f);
            win.draw(m);
        }
    }

    // ── Phase Step ghost dot ──────────────────────────────────────────────────
    {
        int psLvl = upgradeCounts[static_cast<int>(UpgradeID::PHASE_STEP)];
        if (psLvl > 0 && gStepPlaced) {
            float pulse = std::sin(phaseFlash * 8.f) * 0.3f + 0.7f;
            sf::RectangleShape ghost(player.shape.getSize());
            ghost.setPosition(phaseStepGhost);
            ghost.setFillColor(sf::Color(180, 60, 255, static_cast<uint8_t>(160.f * pulse)));
            ghost.setOutlineColor(sf::Color(220, 140, 255, static_cast<uint8_t>(220.f * pulse)));
            ghost.setOutlineThickness(2.f);
            win.draw(ghost);
        }
    }

    // ── Bullet Time screen tint ───────────────────────────────────────────────
    {   // the blue time-slow filter is shared by Bullet Time, Time Buffer and Last Frame
        float amt = 0.f;
        if (bulletTimeActive) amt = std::max(amt, std::min(1.f, bulletTimeTimer / 0.3f));
        if (gTimeBuffer > 0.f) amt = std::max(amt, std::min(1.f, gTimeBuffer / 0.15f));
        if (gLastFrameSlow)    amt = 1.f;
        if (amt > 0.f) {
            sf::RectangleShape tint(sf::Vector2f((float)LW, (float)LH));
            tint.setFillColor(sf::Color(20, 60, 120, static_cast<uint8_t>(55.f * amt)));
            win.draw(tint);
        }
    }

    // ── VOID phase desaturation overlay (replaces FRACTURE blink) ────────────
    if (!attract && currentPhase == PhaseType::VOID) {   // (no extra darkness in the demo behind the menu)
        sf::RectangleShape tint(sf::Vector2f((float)LW, (float)LH));
        tint.setFillColor(pal::c(0, 0, 0, 40));
        win.draw(tint);
    }

    // ── Absorb: a green frame while the window is open, a ring when a hit was absorbed ──
    if (!attract && (gAbsorbArmed || gAbsorbFlash > 0.f)) {
        const sf::Vector2f pc = player.getCenter();
        if (gAbsorbArmed) {
            const float pulse = 0.5f + 0.5f * std::sin(gRunTime * 14.f);
            sf::RectangleShape fr(sf::Vector2f(20.f + 3.f * pulse, 20.f + 3.f * pulse));
            fr.setOrigin(fr.getSize() * 0.5f); fr.setPosition(pc);
            fr.setFillColor(sf::Color::Transparent);
            fr.setOutlineThickness(1.5f);
            fr.setOutlineColor(pal::GREEN(static_cast<int>(150 + 105 * pulse)));
            win.draw(fr);
        }
        if (gAbsorbFlash > 0.f) {
            const float k = gAbsorbFlash / 0.5f;   // 1 -> 0
            const float sz = 14.f + (1.f - k) * 46.f;
            sf::RectangleShape ring(sf::Vector2f(sz, sz));
            ring.setOrigin(ring.getSize() * 0.5f); ring.setPosition(pc);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(2.f);
            ring.setOutlineColor(pal::GREEN(static_cast<int>(255.f * k)));
            win.draw(ring);
        }
    }

    // ── Player trail: fading afterimages (long while dodge-rolling) ───────────
    if (!attract && gVanishTimer <= 0.f && !(isDead && gDeathT >= DEATH_FREEZE)) {
        const sf::Vector2f tsz = player.shape.getSize();
        for (const auto& p : gTrail) {
            float k = std::clamp(p.t / p.life, 0.f, 1.f);        // 1 = fresh, 0 = gone
            float sz = 0.45f + 0.55f * k;
            sf::RectangleShape r(tsz * sz);
            r.setOrigin(r.getSize() * 0.5f);
            r.setPosition(p.pos + tsz * 0.5f);
            bool roll = p.life > 0.3f;
            r.setFillColor(roll ? sf::Color(255, 170, 235, static_cast<uint8_t>(95.f * k))
                : sf::Color(255, 80, 200, static_cast<uint8_t>(55.f * k)));
            win.draw(r);
        }
    }

    // ── Player model: invincibility is shown ON the model (never hidden) ───────
    if (!attract && !(isDead && gDeathT >= DEATH_FREEZE)) {   // after the freeze the player has shattered; the demo has no visible player
        const sf::Color PINK(pal::c(255, 80, 200));
        const sf::Vector2f psz = player.shape.getSize();
        const sf::Vector2f ppos = player.shape.getPosition();
        auto mix = [](sf::Color a, sf::Color b, float t) {
            t = std::clamp(t, 0.f, 1.f);
            return sf::Color(
                static_cast<uint8_t>(a.r + (b.r - a.r) * t),
                static_cast<uint8_t>(a.g + (b.g - a.g) * t),
                static_cast<uint8_t>(a.b + (b.b - a.b) * t));
            };
        auto outline = [&](float grow, sf::Color fillC, sf::Color lineC, float thick) {
            sf::RectangleShape r(psz + sf::Vector2f(grow * 2.f, grow * 2.f));
            r.setPosition(ppos - sf::Vector2f(grow, grow));
            r.setFillColor(fillC);
            r.setOutlineColor(lineC);
            r.setOutlineThickness(thick);
            win.draw(r);
            };
        sf::Color fill = PINK;

        // Orb Magnet: faint gold square showing the pull area
        int magLvl = upgradeCounts[static_cast<int>(UpgradeID::ORB_MAGNET)];
        if (magLvl > 0) {
            float r = ORB_MAGNET_R[std::min(magLvl - 1, 2)];
            float pulse = 0.75f + 0.25f * std::sin(phaseFlash * 3.f);
            sf::Vector2f c = player.getCenter();
            sf::RectangleShape field(sf::Vector2f(r * 2.f, r * 2.f));
            field.setPosition(c - sf::Vector2f(r, r));
            field.setFillColor(pal::c(255, 215, 60, 12));
            field.setOutlineColor(sf::Color(255, 215, 60, static_cast<uint8_t>(70.f * pulse)));
            field.setOutlineThickness(1.f);
            win.draw(field);
        }

        // Slow Aura: faint square showing where shots slow down
        int auraL = upgradeCounts[static_cast<int>(UpgradeID::SLOW_AURA)];
        if (auraL > 0) {
            float r = AURA_R[std::min(auraL - 1, 2)];
            float pulse = 0.75f + 0.25f * std::sin(phaseFlash * 4.f);
            sf::Vector2f c = player.getCenter();
            sf::RectangleShape aura(sf::Vector2f(r * 2.f, r * 2.f));
            aura.setPosition(c - sf::Vector2f(r, r));
            aura.setFillColor(pal::c(140, 200, 255, 10));
            aura.setOutlineColor(sf::Color(140, 200, 255, static_cast<uint8_t>(80.f * pulse)));
            aura.setOutlineThickness(1.f);
            win.draw(aura);
        }

        // Shield: steady blue ring
        if (shieldActive)
            outline(4.f, sf::Color::Transparent, pal::c(80, 200, 255, 210), 2.f);

        // Mirror: silver ring while reflecting
        if (gMirrorTimer > 0.f) {
            float fade = std::min(1.f, gMirrorTimer / 0.25f);
            outline(7.f, sf::Color(210, 225, 255, static_cast<uint8_t>(40.f * fade)),
                sf::Color(235, 242, 255, static_cast<uint8_t>(230.f * fade)), 2.f);
        }

        // Panic: pulsing red outline at 1 HP
        if (gPanicActive) {
            float pulse = 0.6f + 0.4f * std::sin(phaseFlash * 12.f);
            outline(3.f, sf::Color::Transparent, sf::Color(255, 60, 60, static_cast<uint8_t>(220.f * pulse)), 1.5f);
        }

        // Phase Sight: golden aura, smooth pulse, fades out softly
        if (phaseSightTimer > 0.f) {
            float fade = std::min(1.f, phaseSightTimer / 0.5f);
            float pulse = 0.65f + 0.35f * std::sin(phaseFlash * 9.f);
            outline(5.f, sf::Color(255, 220, 90, static_cast<uint8_t>(55.f * pulse * fade)),
                sf::Color(255, 225, 110, static_cast<uint8_t>(235.f * pulse * fade)), 2.f);
            fill = mix(fill, pal::c(255, 240, 170), 0.55f * fade);
        }

        // Dodge roll: cyan afterimages trailing behind the roll
        if (dodgeActive) {
            sf::Vector2f dir = dodgeVel;
            float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
            if (len > 1.f) dir /= len;
            for (int i = 3; i >= 1; --i) {
                sf::RectangleShape ghost(psz);
                ghost.setPosition(ppos - dir * (static_cast<float>(i) * 7.f));
                ghost.setFillColor(sf::Color(120, 255, 255, static_cast<uint8_t>(120 - i * 28)));
                win.draw(ghost);
            }
            fill = mix(fill, pal::c(150, 255, 255), 0.6f);
        }

        // Hit i-frames: white flash that fades back to pink, with a small expanding halo
        if (player.invTime > 0.f) {
            float t = std::min(1.f, player.invTime / std::max(0.1f, player.invDuration));
            fill = mix(fill, pal::WHITE(), 0.85f * t);
            outline((1.f - t) * 8.f, sf::Color::Transparent,
                sf::Color(255, 255, 255, static_cast<uint8_t>(200.f * t)), 1.5f);
        }

        if (gVanishTimer > 0.f) {
            // Vanish: only a faint outline marks the spot; fades back in during the last 0.25 s
            float back = gVanishTimer < 0.25f ? 1.f - gVanishTimer / 0.25f : 0.f;
            float pulse = 0.6f + 0.4f * std::sin(phaseFlash * 10.f);
            outline(0.f, sf::Color::Transparent,
                sf::Color(190, 170, 255, static_cast<uint8_t>(110.f * pulse * (1.f - back))), 1.f);
            player.shape.setFillColor(sf::Color(fill.r, fill.g, fill.b, static_cast<uint8_t>(255.f * back)));
            player.draw(win);
            player.shape.setFillColor(PINK);
        }
        else {
            if (gInvisTimer > 0.f) fill.a = 70;   // Invisible: you can barely see yourself
            if (gLuckyFlash > 0.f)
                outline(6.f * (1.f - gLuckyFlash / 0.5f) + 2.f, sf::Color::Transparent,
                    sf::Color(150, 255, 150, static_cast<uint8_t>(230.f * (gLuckyFlash / 0.5f))), 1.5f);
            player.shape.setFillColor(fill);
            player.draw(win);
            player.shape.setFillColor(PINK);
        }
    }
    for (auto& a : attacks) a.draw(win);
    for (auto& l : lasers)  l.draw(win);
    for (auto& o : orbs)    o.draw(win);
    for (const auto& p : gOrbRings) {   // orb pickup pop: an expanding square ring
        float k = std::clamp(p.t / p.life, 0.f, 1.f);            // 1 -> 0
        float sz = 8.f + 34.f * (1.f - k);
        sf::RectangleShape r(sf::Vector2f(sz, sz));
        r.setOrigin(r.getSize() * 0.5f);
        r.setPosition(p.pos);
        r.setFillColor(sf::Color::Transparent);
        r.setOutlineThickness(1.5f);
        r.setOutlineColor(sf::Color(255, 240, 140, static_cast<uint8_t>(230.f * k)));
        win.draw(r);
    }
    for (const auto& p : gOrbParts) {   // orb pickup pop: bright sparks
        float k = std::clamp(p.t / p.life, 0.f, 1.f);
        float sz = 2.5f + 4.f * k;
        sf::RectangleShape r(sf::Vector2f(sz, sz));
        r.setOrigin(r.getSize() * 0.5f);
        r.setPosition(p.pos);
        r.setFillColor(sf::Color(255, 235, 90, static_cast<uint8_t>(255.f * std::min(1.f, k * 1.6f))));
        win.draw(r);
        sf::RectangleShape core(sf::Vector2f(sz * 0.5f, sz * 0.5f));   // white-hot centre
        core.setOrigin(core.getSize() * 0.5f);
        core.setPosition(p.pos);
        core.setFillColor(sf::Color(255, 255, 230, static_cast<uint8_t>(255.f * std::min(1.f, k * 1.6f))));
        win.draw(core);
    }
    for (auto& m : mines)   m.draw(win);
    for (auto& sz : slowZones) sz.draw(win);
    for (auto& z : dotZones) z.draw(win, phaseFlash);

    if (!attract && currentPhase == PhaseType::VOID) {
        // Drain color from everything drawn so far by blending a desaturating layer.
        // Two-pass: dark overlay to kill saturation, then light gray to lift midtones.
        sf::RectangleShape desat(sf::Vector2f((float)LW, (float)LH));
        desat.setFillColor(pal::c(20, 20, 20, 200));
        win.draw(desat);
    }

    // ── Burst (orb pickup): small square pulse ────────────────────────────────
    for (auto& b : gBursts) {
        float k = 1.f - b.t / 0.3f;
        float half = b.r * (0.35f + 0.65f * k);
        sf::RectangleShape sq(sf::Vector2f(half * 2.f, half * 2.f));
        sq.setOrigin(sf::Vector2f(half, half));
        sq.setPosition(b.pos);
        sq.setFillColor(sf::Color(255, 230, 120, static_cast<uint8_t>(30.f * (1.f - k))));
        sq.setOutlineColor(sf::Color(255, 240, 160, static_cast<uint8_t>(230.f * (1.f - k))));
        sq.setOutlineThickness(2.f);
        win.draw(sq);
    }

    // ── Clear shockwave ───────────────────────────────────────────────────────
    if (gClearFlash > 0.f) {
        float k = 1.f - gClearFlash / 0.5f;
        float r = 20.f + k * static_cast<float>(std::max(LW, LH));
        sf::RectangleShape ring(sf::Vector2f(r * 2.f, r * 2.f));   // square shockwave
        ring.setOrigin(sf::Vector2f(r, r));
        ring.setPosition(gClearOrigin);
        ring.setFillColor(sf::Color(255, 255, 255, static_cast<uint8_t>(40.f * (1.f - k))));
        ring.setOutlineColor(sf::Color(255, 255, 255, static_cast<uint8_t>(220.f * (1.f - k))));
        ring.setOutlineThickness(4.f);
        win.draw(ring);
    }

    if (attract) { win.setView(gameView); return; }   // demo behind the menu: arena only, no HUD

    // ── Active ability recharge bar: right above the HP bar, easy to read at a glance ──
    if (!classic && fontLoaded) {
        const ActiveBar ab = activeBarOf(*this);
        if (ab.has) {
            const float BX = static_cast<float>(LW) * 0.5f - ACTIVEBAR_W * 0.5f;
            const float pulse = 0.5f + 0.5f * std::sin(gRunTime * 9.f);
            sf::RectangleShape bg(sf::Vector2f(ACTIVEBAR_W, ACTIVEBAR_H));
            bg.setPosition(sf::Vector2f(BX, ACTIVEBAR_Y));
            bg.setFillColor(pal::INK(230));
            bg.setOutlineThickness(ab.ready ? 2.f : 1.f);
            bg.setOutlineColor(ab.ready ? sf::Color(ab.col.r, ab.col.g, ab.col.b, static_cast<uint8_t>(150 + 105 * pulse)) : pal::SLATE());
            win.draw(bg);
            sf::RectangleShape fill(sf::Vector2f(ACTIVEBAR_W * ab.frac, ACTIVEBAR_H));
            fill.setPosition(sf::Vector2f(BX, ACTIVEBAR_Y));
            sf::Color fc = ab.col;
            if (ab.ready) fc = sf::Color(static_cast<uint8_t>(ab.col.r + (255 - ab.col.r) * 0.35f * pulse), static_cast<uint8_t>(ab.col.g + (255 - ab.col.g) * 0.35f * pulse), static_cast<uint8_t>(ab.col.b + (255 - ab.col.b) * 0.35f * pulse));
            else if (ab.running) fc = pal::WHITE();
            else fc = sf::Color(ab.col.r / 2, ab.col.g / 2, ab.col.b / 2);   // dim while recharging
            fill.setFillColor(fc);
            win.draw(fill);
            const std::string key = "[" + keys::keyName(keys::get(Act::ACTIVE)) + "] " + ab.name;
            std::string status = ab.running ? (ab.note.empty() ? std::string("ACTIVE") : ab.note) : (ab.ready ? (ab.note.empty() ? "READY" : ab.note) : std::to_string(static_cast<int>(std::ceil(ab.left))) + "s");
            ui::text(win, font, key, BX, ACTIVEBAR_Y - 11.f, 8.f, ab.ready ? ab.col : pal::GREY());
            ui::text(win, font, status, BX + ACTIVEBAR_W, ACTIVEBAR_Y - 11.f, 8.f, ab.ready ? pal::WHITE() : pal::GREY(), 2);
        }
    }

    // ── HP bar (pacifist: a hit counter instead) ──────────────────────────────
    if (!pacifist) {
        sf::RectangleShape hpBg(sf::Vector2f(150.f, 10.f));
        hpBg.setPosition(sf::Vector2f((float)LW / 2.f - 75.f, 380.f));
        hpBg.setFillColor(pal::c(50, 50, 50));
        win.draw(hpBg);
        sf::RectangleShape hpFg(sf::Vector2f(
            150.f * (float)player.hp / (float)player.maxHp, 10.f));
        hpFg.setPosition(sf::Vector2f((float)LW / 2.f - 75.f, 380.f));
        hpFg.setFillColor(pal::RED());
        win.draw(hpFg);
    }

    if (fontLoaded) {
        if (pacifist)
            ui::text(win, font, "HITS  " + std::to_string(gHitCount), (float)LW * 0.5f, 376.f, 16.f, pal::c(255, 255, 255), 1);
        else
            ui::text(win, font, std::to_string(player.hp) + " / " + std::to_string(player.maxHp),
                (float)LW / 2.f + 82.f, 379.f, 10.f, pal::c(220, 80, 80, 220));

        // ── SCORE: big, loud and always moving ───────────────────────────────────────
        {
            const int   shown = static_cast<int>(gScoreShown);
            const int   tier = static_cast<int>(score / SCORE_TIER_STEP);
            static const int RAMP[] = { 5, 12, 9, 8, 16 };                    // white, cyan, yellow, orange, pink
            static const int RAINBOW[] = { 6, 8, 9, 10, 12, 13, 15, 16 };      // past 5000 it cycles every hue
            const sf::Color base = tier < 5 ? pal::entry(RAMP[tier])
                : pal::entry(RAINBOW[static_cast<int>(gRunTime * 8.f) % 8]);
            const float pop = gScorePulse;                                    // 1 -> 0 after each 100
            const float beat = 0.5f + 0.5f * std::sin(gRunTime * 5.f);         // constant shimmer
            auto toWhite = [](sf::Color c, float k) {
                k = std::clamp(k, 0.f, 1.f);
                return sf::Color(static_cast<uint8_t>(c.r + (255 - c.r) * k), static_cast<uint8_t>(c.g + (255 - c.g) * k),
                    static_cast<uint8_t>(c.b + (255 - c.b) * k));
                };
            const sf::Color hot = toWhite(base, 0.6f * pop + 0.18f * beat);
            const sf::Color dark(static_cast<uint8_t>(base.r / 3), static_cast<uint8_t>(base.g / 3), static_cast<uint8_t>(base.b / 3), 230);
            const float RX = static_cast<float>(LW) - SCORE_RIGHT_MARGIN;

            ui::text(win, font, "SCORE", RX, SCORE_LABEL_Y, 8.f, sf::Color(base.r, base.g, base.b, 200), 2);
            const std::string num = std::to_string(shown);
            const float zoom = 1.f + SCORE_POP_ZOOM * pop;
            const float ty = SCORE_NUMBER_Y;
            for (float ox = -SCORE_OUTLINE; ox <= SCORE_OUTLINE; ox += SCORE_OUTLINE)                               // thick outline in a dark shade of the tier colour
                for (float oy = -SCORE_OUTLINE; oy <= SCORE_OUTLINE; oy += SCORE_OUTLINE)
                    if (ox != 0.f || oy != 0.f) ui::textScaled(win, font, num, RX + ox, ty + oy, SCORE_NUMBER_SIZE, zoom, dark, 2, false);
            ui::textScaled(win, font, num, RX, ty, SCORE_NUMBER_SIZE, zoom, hot, 2);

            // progress bar to the next 100: thick, with a bright sweep at every milestone
            const float BW = SCORE_BAR_W, bx = RX - BW, by = SCORE_BAR_Y;
            const float prog = std::clamp((score - static_cast<float>(static_cast<int>(score / 100.f)) * 100.f) / 100.f, 0.f, 1.f);
            sf::RectangleShape pbg(sf::Vector2f(BW, SCORE_BAR_H));
            pbg.setPosition(sf::Vector2f(bx, by));
            pbg.setFillColor(sf::Color(base.r, base.g, base.b, 45));
            win.draw(pbg);
            sf::RectangleShape pfg(sf::Vector2f(BW * prog, SCORE_BAR_H));
            pfg.setPosition(sf::Vector2f(bx, by));
            pfg.setFillColor(hot);
            win.draw(pfg);
            if (gScoreSweep > 0.f) {
                const float SW = SCORE_SWEEP_W, p = 1.f - gScoreSweep;
                float x0 = bx + p * (BW + SW) - SW, x1 = x0 + SW;
                float c0 = std::max(x0, bx), c1 = std::min(x1, bx + BW);
                if (c1 > c0) {
                    sf::RectangleShape sw(sf::Vector2f(c1 - c0, SCORE_BAR_H));
                    sw.setPosition(sf::Vector2f(c0, by));
                    sw.setFillColor(pal::WHITE());
                    win.draw(sw);
                }
            }

            // milestone banner (every 500): the number zooms in mid-screen and fades out
            if (gMilestoneBanner > 0.f) {
                const float k = gMilestoneBanner / SCORE_BANNER_TIME;          // 1 -> 0
                const float a = std::min(1.f, k * 3.f);
                const float z = 1.f + SCORE_BANNER_ZOOM * (1.f - k) * (1.f - k);
                sf::Color bc2 = toWhite(base, 0.3f);
                bc2.a = static_cast<uint8_t>(255.f * a);
                ui::textScaled(win, font, std::to_string(gMilestoneValue) + "!", static_cast<float>(LW) * 0.5f,
                    SCORE_BANNER_Y - SCORE_BANNER_RISE * (1.f - k), SCORE_NUMBER_SIZE, z, bc2, 1);
            }
        }
    }

    // ── Phase name label ──────────────────────────────────────────────────────
    win.setView(gameView);

    // ── Screen-edge glow: green when Lucky saves you, red when you get hit ─────
    {
        auto edgeGlow = [&](sf::Color c, float amount, float strength) {
            if (amount <= 0.01f) return;
            const int N = 8;
            const float TH = 26.f;
            const float W = static_cast<float>(LW), H = static_cast<float>(LH);
            sf::Color col(c.r, c.g, c.b, static_cast<uint8_t>(std::min(255.f, strength * amount)));
            auto rect = [&](float x, float y, float w, float h) {
                if (w <= 0.f || h <= 0.f) return;
                sf::RectangleShape r(sf::Vector2f(w, h));
                r.setPosition(sf::Vector2f(x, y));
                r.setFillColor(col);
                win.draw(r);
                };
            for (int i = 0; i < N; ++i) {   // stacked frames: strongest at the very edge
                float in = TH * static_cast<float>(i + 1) / N;
                rect(0.f, 0.f, W, in);
                rect(0.f, H - in, W, in);
                rect(0.f, in, in, H - 2.f * in);
                rect(W - in, in, in, H - 2.f * in);
            }
            };
        edgeGlow(pal::c(70, 255, 110), std::max(0.f, gLuckyFlash / 0.5f), 38.f);   // Lucky negated a hit
        // An upgrade was reached (the waiting count went up): same flash, in yellow. gPendingPop runs 1 -> 0 over 0.9 s,
        // so this uses its first 0.5 s to match the 0.5 s Lucky flash.
        if (gPendingDelta > 0 && gPendingPop > 0.f)
            edgeGlow(pal::c(255, 215, 40), std::max(0.f, (gPendingPop - 0.4444f) / 0.5556f), 38.f);
        edgeGlow(pal::c(255, 40, 40), gHitGlow, 36.f);
    }

    if (phaseNameTimer > 0.f && fontLoaded) {
        float   alpha = std::min(1.f, phaseNameTimer / 0.6f);
        uint8_t a = static_cast<uint8_t>(220.f * alpha);
        sf::Color nameCol(pCol.r, pCol.g, pCol.b, a);

        ui::text(win, font, phaseName(), (float)LW * 0.5f, 17.f, 22.f, nameCol, 1);
    }

    // ── Left HUD: phase info + upgrade list ───────────────────────────────────
    if (fontLoaded) {
        const float PX = 8.f, PW = 96.f;
        const sf::Color DIMC(pal::c(130, 130, 155));
        const sf::Color GOLDC(pal::c(255, 200, 60));

        auto txt = [&](const std::string& str, float x, float y, float px, sf::Color col, bool right = false) {
            ui::text(win, font, str, x, y, px, col, right ? 2 : 0);
            };
        auto drawBar = [&](float x, float y, float w, float frac, sf::Color col) {
            frac = std::clamp(frac, 0.f, 1.f);
            sf::RectangleShape bg(sf::Vector2f(w, 3.f));
            bg.setPosition(sf::Vector2f(x, y));
            bg.setFillColor(pal::c(255, 255, 255, 30));
            win.draw(bg);
            sf::RectangleShape fg(sf::Vector2f(w * frac, 3.f));
            fg.setPosition(sf::Vector2f(x, y));
            fg.setFillColor(col);
            win.draw(fg);
            };
        auto drawBox = [&](float y, float h, sf::Color col) {
            sf::RectangleShape r(sf::Vector2f(PW, h));
            r.setPosition(sf::Vector2f(PX, y));
            r.setFillColor(sf::Color(col.r, col.g, col.b, 18));
            r.setOutlineColor(sf::Color(col.r, col.g, col.b, 70));
            r.setOutlineThickness(1.f);
            win.draw(r);
            };
        auto secs = [](float t) {
            return std::to_string(static_cast<int>(std::ceil(std::max(0.f, t)))) + "s";
            };

        // ── Phase panel ──
        const float PY = 34.f;
        drawBox(PY, 48.f, pCol);
        txt("PHASE", PX + 5.f, PY + 4.f, 7.f, DIMC);
        txt(phaseName(), PX + 5.f, PY + 13.f, 11.f, pCol);
        txt(PHASES[std::clamp(static_cast<int>(currentPhase), 0, 9)].desc,
            PX + 5.f, PY + 27.f, 7.f, DIMC);
        if (phaseChanging) {
            txt("SHIFTING...", PX + 5.f, PY + 38.f, 7.f, pCol);
            drawBar(8.f, static_cast<float>(LH) - 7.f, static_cast<float>(LW) - 16.f, phaseTransition / 2.f, pCol);
        }
        else {
            txt("SHIFT IN " + secs(phaseTimer), PX + 5.f, PY + 38.f, 7.f, pal::c(200, 200, 215));
            drawBar(8.f, static_cast<float>(LH) - 7.f, static_cast<float>(LW) - 16.f, phaseTimer / 25.f, pCol);
        }

        // ── Ability panels: the active ability (picked at the start of the run, used with its key), then the passives ──
        const float UY = PY + 48.f + 8.f;
        const float ROW_H = 24.f;
        const float MAX_Y = 356.f;
        std::vector<int> ownedActive, ownedPassive;
        for (int i = 0; i < UPGRADE_COUNT; ++i)
            if (upgradeCounts[i] > 0 && UPGRADE_DEFS[i].cap > 0)
                (UPGRADE_DEFS[i].active ? ownedActive : ownedPassive).push_back(i);

        auto drawSection = [&](const std::vector<int>& owned, float top, const std::string& title, const char* emptyText, sf::Color boxCol) -> float {
            int maxRows = static_cast<int>((MAX_Y - (top + 14.f)) / ROW_H);
            int shown = std::max(0, std::min(static_cast<int>(owned.size()), maxRows));
            const float boxH = 16.f + std::max(1, shown) * ROW_H - 4.f;
            drawBox(top, boxH, boxCol);
            txt(title, PX + 5.f, top + 4.f, 7.f, DIMC);
            if (owned.empty())
                txt(emptyText, PX + 5.f, top + 16.f, 8.f, pal::c(80, 80, 100));

            for (int r = 0; r < shown; ++r) {
                int idx = owned[r];
                UpgradeID id = static_cast<UpgradeID>(idx);
                int lvl = upgradeCounts[idx];
                int cap = UPGRADE_DEFS[idx].cap;
                int ti = std::min(lvl - 1, 2);
                float ry = top + 14.f + r * ROW_H;

                std::string st;
                sf::Color sc(200, 200, 200);
                float frac = -1.f;

                switch (id) {
                case UpgradeID::SHIELD:
                    if (shieldActive) { st = "READY"; sc = pal::c(80, 200, 255); }
                    else { st = secs(shieldRecharge); sc = pal::c(80, 120, 180); }
                    break;
                case UpgradeID::DODGE_ROLL:
                    if (dodgeActive) { st = "ROLLING"; sc = pal::c(200, 255, 100); }
                    else if (dodgeCooldown > 0.f) {
                        st = secs(dodgeCooldown); sc = pal::c(80, 160, 80);
                        frac = 1.f - dodgeCooldown / DODGE_COOLS[ti];
                    }
                    else { st = "[" + keys::keyName(keys::get(Act::ACTIVE)) + "]"; sc = pal::c(100, 255, 120); }
                    break;
                case UpgradeID::PHASE_STEP:
                    if (phaseStepCooldown > 0.f) {
                        st = secs(phaseStepCooldown); sc = pal::c(140, 60, 180);
                        frac = 1.f - phaseStepCooldown / STEP_COOLS[ti];
                    }
                    else if (gStepPlaced) { st = "RECALL"; sc = pal::c(230, 140, 255); }
                    else { st = "[" + keys::keyName(keys::get(Act::ACTIVE)) + "] MARK"; sc = pal::c(200, 80, 255); }
                    break;
                case UpgradeID::VANISH:
                    if (gVanishTimer > 0.f) {
                        st = "HIDDEN"; sc = pal::c(190, 170, 255);
                        frac = gVanishTimer / VANISH_DUR[ti];
                    }
                    else if (gVanishCd > 0.f) {
                        st = secs(gVanishCd); sc = pal::c(110, 100, 150);
                        frac = 1.f - gVanishCd / VANISH_CDS[ti];
                    }
                    else { st = "[" + keys::keyName(keys::get(Act::ACTIVE)) + "]"; sc = pal::c(215, 200, 255); }
                    break;
                case UpgradeID::BULLET_TIME:
                    if (bulletTimeActive) {
                        st = "ACTIVE"; sc = pal::c(100, 180, 255);
                        frac = bulletTimeTimer / BT_DURATIONS[ti];
                    }
                    else if (bulletTimeCooldown > 0.f) {
                        st = secs(bulletTimeCooldown); sc = pal::c(60, 100, 180);
                        frac = 1.f - bulletTimeCooldown / BT_COOLS[ti];
                    }
                    else { st = "[" + keys::keyName(keys::get(Act::ACTIVE)) + "]"; sc = pal::c(80, 160, 255); }
                    break;
                case UpgradeID::SACRIFICE:
                    if (player.maxHp > SACRIFICE_HP_COST) { st = "[" + keys::keyName(keys::get(Act::ACTIVE)) + "]"; sc = pal::c(220, 80, 80); }
                    else { st = "MIN HP"; sc = pal::c(100, 100, 100); }
                    break;
                case UpgradeID::LAST_STAND:
                    if (lastStandUsed) { st = "USED";  sc = pal::c(100, 100, 100); }
                    else { st = "READY"; sc = pal::c(255, 80, 80); }
                    break;
                case UpgradeID::PHASE_SIGHT:
                    if (phaseSightTimer > 0.f) {
                        st = "SAFE " + secs(phaseSightTimer); sc = pal::c(255, 255, 255);
                        frac = phaseSightTimer / PS_DURATIONS[ti];
                    }
                    else { st = "PHASE END"; sc = pal::c(120, 120, 140); }
                    break;
                case UpgradeID::CLEAR:
                    if (gClearCd > 0.f) {
                        st = secs(gClearCd); sc = pal::c(150, 150, 150);
                        frac = 1.f - gClearCd / CLEAR_CDS[ti];
                    }
                    else { st = "[" + keys::keyName(keys::get(Act::ACTIVE)) + "]"; sc = pal::c(255, 255, 255); }
                    break;
                case UpgradeID::GRAZE:
                    st = "x" + std::to_string(gGrazes) + " +" + std::to_string(gGrazeHeals) + "HP"; sc = pal::c(255, 220, 120);
                    break;
                case UpgradeID::ABSORB:
                    if (gAbsorbArmed) {
                        st = "ARMED"; sc = pal::GREEN();
                        frac = 1.f;
                    }
                    else if (gAbsorbCd > 0.f) {
                        st = secs(gAbsorbCd); sc = pal::c(60, 140, 80);
                        frac = 1.f - gAbsorbCd / ABSORB_COOLS[ti];
                    }
                    else { st = "[" + keys::keyName(keys::get(Act::ACTIVE)) + "]"; sc = pal::GREEN(); }
                    break;
                case UpgradeID::MIRROR:
                    if (gMirrorTimer > 0.f) {
                        st = "ACTIVE"; sc = pal::c(210, 225, 255);
                        frac = gMirrorTimer / MIRROR_DUR[ti];
                    }
                    else if (gMirrorCd > 0.f) {
                        st = secs(gMirrorCd); sc = pal::c(120, 130, 160);
                        frac = 1.f - gMirrorCd / MIRROR_CDS[ti];
                    }
                    else { st = "[" + keys::keyName(keys::get(Act::ACTIVE)) + "]"; sc = pal::c(235, 242, 255); }
                    break;
                case UpgradeID::MOMENTUM: {
                    const int mx = static_cast<int>(MOMENTUM_MAX_STACKS[std::min(std::max(lvl, 1) - 1, 2)]);
                    st = "x" + std::to_string(momentumStacks); sc = pal::c(255, 210, 90);
                    frac = (momentumStacks >= mx) ? 1.f : momentumTimer / MOMENTUM_STEP_TIME;
                    break;
                }
                case UpgradeID::BURST:
                    if (burstCd > 0.f) { st = secs(burstCd); sc = pal::c(160, 140, 80); frac = 1.f - burstCd / BURST_CDS[std::min(std::max(lvl, 1) - 1, 2)]; }
                    else { st = "READY"; sc = pal::c(255, 230, 120); }
                    break;
                case UpgradeID::STIM:
                    if (stimTimer > 0.f) {
                        st = "FAST"; sc = pal::c(255, 190, 90);
                        frac = stimTimer / STIM_DUR[ti];
                    }
                    else if (stimCd > 0.f) {
                        st = secs(stimCd); sc = pal::c(160, 110, 60);
                        frac = 1.f - stimCd / STIM_CDS[ti];
                    }
                    else { st = "[" + keys::keyName(keys::get(Act::ACTIVE)) + "]"; sc = pal::c(255, 190, 90); }
                    break;
                case UpgradeID::PANIC:
                    if (gPanicActive) { st = "PANIC!"; sc = pal::c(255, 70, 70); }
                    else { st = "ARMED";  sc = pal::c(150, 90, 90); }
                    break;
                case UpgradeID::LUCKY:
                    st = std::to_string(static_cast<int>(LUCKY_CHANCE[ti])) + "%"; sc = pal::c(120, 230, 120);
                    break;
                case UpgradeID::INVISIBLE:
                    if (gInvisTimer > 0.f) {
                        st = "HIDDEN"; sc = pal::c(205, 205, 255);
                        frac = gInvisTimer / INVIS_DUR[ti];
                    }
                    else {
                        st = secs(gInvisCd); sc = pal::c(110, 110, 150);
                        frac = 1.f - gInvisCd / INVIS_PERIOD[ti];
                    }
                    break;
                case UpgradeID::ADAPTIVE:
                    if (!gAdaptiveUsed) { st = "1ST: MAX 1"; sc = pal::c(255, 170, 80); }
                    else { st = "USED";   sc = pal::c(100, 100, 100); }
                    break;
                case UpgradeID::BULWARK:
                    st = "+1 DMG"; sc = pal::c(255, 120, 120);
                    break;
                case UpgradeID::POWER_DRAW:
                    if (gPowerArmed) { st = "NEXT x2"; sc = pal::c(255, 200, 60); }
                    else { st = "USED";    sc = pal::c(100, 100, 100); }
                    break;
                default: break;
                }

                drawIcon(win, id, sf::Vector2f(PX + 5.f, ry + 2.f), 14.f, iconColor(id));
                txt(UPGRADE_DEFS[idx].name, PX + 22.f, ry, 8.f, pal::c(225, 225, 235));

                drawLevelDots(win, sf::Vector2f(PX + 22.f, ry + 14.f), cap, lvl, GOLDC, 0.8f);
                if (!st.empty()) txt(st, PX + PW - 5.f, ry + 10.f, 7.f, sc, true);
                if (frac >= 0.f) drawBar(PX + 5.f, ry + 19.f, PW - 10.f, frac, sc);
            }
            return top + boxH;
            };

        float nextY = UY;
        if (!classic)   // classic mode has no abilities at all
            nextY = drawSection(ownedActive, nextY, "ACTIVE  [" + keys::keyName(keys::get(Act::ACTIVE)) + "]", "none", pal::c(255, 200, 60)) + 8.f;
        drawSection(ownedPassive, nextY, classic ? "UPGRADES" : "PASSIVE", classic ? "classic mode" : "none yet", pal::c(180, 180, 255));
    }

    // ── Upgrade badge (always visible): waiting level-ups + the [U] shortcut ──────
    if (!isDead && !isDrafting && !classic && fontLoaded) {
        const sf::FloatRect r = getChoiceCardRects()[4];
        const bool  ready = pendingUpgradeCount > 0;
        const float pulse = 0.5f + 0.5f * std::sin(gRunTime * 6.f);
        const float pop = gPendingPop;
        const sf::Color GOLDB(pal::c(255, 215, 60)), CALM(pal::c(110, 160, 255));
        auto T = [&](const std::string& str, float x, float y, float px, sf::Color col, int align = 0) {
            ui::text(win, font, str, x, y, px, col, align);
            };

        // panel: flashes when the count changes (it no longer grows)
        sf::Color fill = ready ? pal::c(60, 46, 8, 235) : pal::c(14, 18, 34, 225);
        if (pop > 0.f) {
            sf::Color flash = (gPendingDelta > 0) ? pal::c(255, 235, 120) : pal::c(200, 220, 255);
            float k = pop * 0.55f;
            fill = sf::Color(static_cast<uint8_t>(fill.r + (flash.r - fill.r) * k),
                static_cast<uint8_t>(fill.g + (flash.g - fill.g) * k),
                static_cast<uint8_t>(fill.b + (flash.b - fill.b) * k), 240);
        }
        sf::RectangleShape b(r.size);
        b.setPosition(r.position);
        b.setFillColor(fill);
        b.setOutlineThickness(ready ? 2.5f : 1.f);
        b.setOutlineColor(ready ? sf::Color(GOLDB.r, GOLDB.g, GOLDB.b, static_cast<uint8_t>(140 + 115 * pulse))
            : sf::Color(CALM.r, CALM.g, CALM.b, 150));
        win.draw(b);

        const float cx = r.position.x, cy = r.position.y;
        if (ready) {
            // big number, left (it changes colour when the count changes, but no longer swells)
            const std::string n = std::to_string(pendingUpgradeCount);
            sf::Text num(font, n, static_cast<unsigned int>(BADGE_NUM_SIZE * 4.f));
            const float ns = 0.25f;
            num.setScale({ ns, ns });
            sf::FloatRect nb = num.getLocalBounds();
            num.setOrigin({ nb.position.x + nb.size.x * 0.5f, nb.position.y + nb.size.y * 0.5f });
            num.setPosition(sf::Vector2f(cx + BADGE_NUM_X, cy + BADGE_NUM_Y));
            num.setFillColor(sf::Color(255, static_cast<uint8_t>(215 + 40 * pop), static_cast<uint8_t>(60 + 150 * pop)));
            win.draw(num);

            T(pendingUpgradeCount == 1 ? "UPGRADE" : "UPGRADES", cx + BADGE_TEXT_X, cy + BADGE_LINE1_Y, 8.f, GOLDB);
            T("READY", cx + BADGE_TEXT_X, cy + BADGE_LINE2_Y, 8.f, sf::Color(255, 255, 255, static_cast<uint8_t>(150 + 105 * pulse)));
            T("[" + keys::keyName(keys::get(Act::UPGRADES)) + "] OPEN", cx + r.size.x * 0.5f, cy + BADGE_HINT_Y, 7.f,
                pal::c(255, 220, 120, 200), 1);
        }
        else {
            T("[" + keys::keyName(keys::get(Act::UPGRADES)) + "] UPGRADES", cx + r.size.x * 0.5f, cy + BADGE_IDLE_TITLE_Y, 8.f, CALM, 1);
            float frac = std::clamp(charge / 100.f, 0.f, 1.f);
            sf::RectangleShape bg(sf::Vector2f(r.size.x - 2.f * BADGE_BAR_MARGIN, BADGE_BAR_H));
            bg.setPosition(sf::Vector2f(cx + BADGE_BAR_MARGIN, cy + BADGE_BAR_Y));
            bg.setFillColor(pal::c(255, 255, 255, 30));
            win.draw(bg);
            sf::RectangleShape fg(sf::Vector2f((r.size.x - 2.f * BADGE_BAR_MARGIN) * frac, BADGE_BAR_H));
            fg.setPosition(sf::Vector2f(cx + BADGE_BAR_MARGIN, cy + BADGE_BAR_Y));
            fg.setFillColor(sf::Color(CALM.r, CALM.g, CALM.b, 220));
            win.draw(fg);
            T(std::to_string(static_cast<int>(frac * 100.f)) + "% to next", cx + r.size.x * 0.5f, cy + BADGE_PERCENT_Y, 7.f,
                pal::c(130, 130, 155), 1);
        }

        // floating "+1" / "-1" next to the badge when the count changes
        if (pop > 0.f) {
            std::string d = (gPendingDelta > 0 ? "+" : "") + std::to_string(gPendingDelta);
            sf::Color dc = (gPendingDelta > 0) ? pal::c(255, 225, 90) : pal::c(190, 210, 255);
            dc.a = static_cast<uint8_t>(255.f * std::min(1.f, pop * 1.5f));
            T(d, cx - 8.f, cy + 8.f - (1.f - pop) * 14.f, 14.f, dc, 2);
        }
    }

    // ── Death overlay: freeze -> flash + pixel shatter -> results ──────────────
    if (isDead) {
        const float W0 = static_cast<float>(LW), H0 = static_cast<float>(LH);
        {   // the frozen final frame slowly darkens
            const float k = std::clamp((gDeathT - DEATH_FREEZE) / DEATH_DIM_TIME, 0.f, 1.f);
            sf::RectangleShape dim(sf::Vector2f(W0, H0));
            dim.setFillColor(sf::Color(0, 0, 0, static_cast<uint8_t>(DEATH_DIM_ALPHA * k)));
            win.draw(dim);
        }
        for (const auto& s : gShards) {   // the player's pixels fly apart
            const float k = std::clamp(s.t / s.life, 0.f, 1.f);
            sf::RectangleShape r(sf::Vector2f(DEATH_SHARD_SIZE, DEATH_SHARD_SIZE));
            r.setOrigin(r.getSize() * 0.5f);
            r.setPosition(s.pos);
            r.setFillColor(pal::PINK(static_cast<int>(255.f * k)));
            win.draw(r);
        }
        if (gDeathT >= DEATH_FREEZE && gDeathT < DEATH_FREEZE + DEATH_FLASH) {   // white flash
            const float k = 1.f - (gDeathT - DEATH_FREEZE) / DEATH_FLASH;
            sf::RectangleShape fl(sf::Vector2f(W0, H0));
            fl.setFillColor(sf::Color(255, 255, 255, static_cast<uint8_t>(255.f * k)));
            win.draw(fl);
        }
        const float resA = std::clamp((gDeathT - DEATH_RESULTS_AT) / DEATH_RESULTS_FADE, 0.f, 1.f);
        if (resA > 0.f) {   // results fade in over the dimmed, shattered scene
            sf::RectangleShape d(sf::Vector2f(W0, H0));
            d.setFillColor(sf::Color(0, 0, 0, static_cast<uint8_t>(255.f * resA)));
            win.draw(d);
        }
        ui::alpha = resA;
        if (fontLoaded && resA > 0.f) {
            const float W = static_cast<float>(LW), H = static_cast<float>(LH);
            const sf::Color DIMC(pal::c(150, 130, 130)), WHITEC(pal::c(235, 235, 235)), GOLDC(pal::c(255, 200, 60));
            auto T = [&](const std::string& str, float x, float y, float px, sf::Color col, int align = 0) {
                ui::text(win, font, str, x, y, px, col, align);
                };
            auto line = [&](float x, float y, float w) {
                sf::RectangleShape r(sf::Vector2f(w, 1.f));
                r.setPosition(sf::Vector2f(x, y));
                r.setFillColor(pal::c(255, 80, 80, 70));
                win.draw(r);
                };

            T("GAME OVER", W * 0.5f, 16.f, 34.f, pal::c(255, 70, 70), 1);
            line(W * 0.08f, 60.f, W * 0.84f);

            // ── Left column: what happened ──
            const float LX = W * 0.08f, LR = W * 0.47f;
            T("RUN SUMMARY", LX, 72.f, 8.f, DIMC);
            line(LX, 84.f, LR - LX);

            int sec = static_cast<int>(gRunTime);
            char tbuf[24];
            std::snprintf(tbuf, sizeof tbuf, "%d:%02d", sec / 60, sec % 60);

            struct Row { const char* label; std::string value; };
            Row rows[] = {
                { "SCORE",           std::to_string(static_cast<int>(score)) },
                { "TIME SURVIVED",   tbuf },
                { "FINAL PHASE",     phaseName() },
                { "ORBS COLLECTED",  std::to_string(gOrbsCollected) },
            };
            float ry = 98.f;
            for (const Row& r : rows) {
                T(r.label, LX, ry + 2.f, 8.f, DIMC);
                const bool isScore = std::string(r.label) == "SCORE";   // the score is the big number
                T(r.value, LR, ry - (isScore ? 7.f : 0.f), isScore ? 22.f : 12.f, isScore ? GOLDC : WHITEC, 2);
                line(LX, ry + 16.f, LR - LX);
                ry += 32.f;
            }

            // ── Right column: what you picked up ──
            const float RX = W * 0.55f, RR = W * 0.92f;
            T("UPGRADES TAKEN", RX, 72.f, 8.f, DIMC);
            line(RX, 84.f, RR - RX);

            // The active ability first, then the passives (each under its own small heading)
            int listed = 0, hidden = 0, used = 0;
            const int MAX_ROWS = static_cast<int>((H - 40.f - 92.f) / 14.f);
            float uy = 92.f;
            for (int pass = 0; pass < 2; ++pass) {
                const bool wantActive = (pass == 0);
                bool headed = false;
                for (int i = 0; i < UPGRADE_COUNT; ++i) {
                    int n = upgradeCounts[i];
                    if (n <= 0) continue;
                    if (UPGRADE_DEFS[i].active != wantActive) continue;
                    if (used + (headed ? 1 : 2) > MAX_ROWS) { ++hidden; continue; }   // a heading takes a row too
                    if (!headed) {
                        T(wantActive ? "ACTIVE" : "PASSIVE", RX, uy, 7.f, DIMC);
                        uy += 14.f; ++used; headed = true;
                    }
                    int cap = UPGRADE_DEFS[i].cap;
                    if (resA > 0.6f) drawIcon(win, static_cast<UpgradeID>(i), sf::Vector2f(RX, uy - 1.f), 11.f, iconColor(static_cast<UpgradeID>(i)));
                    T(UPGRADE_DEFS[i].name, RX + 16.f, uy, 9.f, WHITEC);
                    if (cap == 0) T("x" + std::to_string(n), RR, uy, 9.f, GOLDC, 2);
                    else if (resA > 0.6f) drawLevelDots(win, sf::Vector2f(RR - static_cast<float>(cap) * 7.f, uy + 5.f), cap, n, GOLDC);
                    uy += 14.f;
                    ++used; ++listed;
                }
            }
            if (listed == 0) T("nothing picked up", RX, uy, 9.f, DIMC);
            if (hidden > 0)  T("+" + std::to_string(hidden) + " more", RX, uy, 8.f, DIMC);

            T("SEED " + seedCode(), W * 0.5f, H - 50.f, 8.f, DIMC, 1);
            if (resultsReady()) {
                const bool blink = (static_cast<int>(gDeathT * 2.5f) % 2) == 0;
                T("ENTER - PLAY A NEW SEED        S - SAME SEED        SPACE - MENU", W * 0.5f, H - 30.f, 10.f,
                    pal::c(255, 255, 255, blink ? 235 : 150), 1);
            }
        }
        ui::alpha = 1.f;
    }

    // ── Pause overlay ─────────────────────────────────────────────────────────
    if (isPaused && fontLoaded) {
        ui::text(win, font, "PAUSED", 6.f, 12.f, 12.f, pal::c(255, 255, 255, 160));
        ui::text(win, font, "ENTER - RESTART (same seed)   SEED " + seedCode(), 6.f, 28.f, 8.f, pal::c(180, 180, 200, 160));
    }
}