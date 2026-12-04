// upgrades.cpp - upgrade offers, the upgrade screen logic, the draft and what each upgrade does
#include "game_internal.h"

// True if Power Draw could give this upgrade 2 levels right now.
bool powerDoubles(const std::array<int, UPGRADE_COUNT>& counts, UpgradeID id) {
    int i = static_cast<int>(id);
    int cap = UPGRADE_DEFS[i].cap;
    return id != UpgradeID::POWER_DRAW && (cap == 0 || counts[i] + 2 <= cap);
}


// BURST: collecting an orb fires a tiny clear around the player
void Game::orbBurst(int lvl) {
    float r = BURST_R[std::min(lvl - 1, 2)];
    sf::Vector2f c = player.getCenter();
    attacks.erase(std::remove_if(attacks.begin(), attacks.end(), [&](Attack& a) {
        if (a.isPushing || !a.active) return false;
        sf::Vector2f d = a.shape.getPosition() - c;
        return std::max(std::abs(d.x), std::abs(d.y)) <= r;
        }), attacks.end());
    gBursts.push_back({ c, 0.3f, r });
    sfx(SND_BURST, 70.f);
}

// ── Upgrade system ────────────────────────────────────────────────────────────

bool Game::upgradeAvailable(UpgradeID id) const {
    if (!UPGRADE_DEFS[static_cast<int>(id)].enabled) return false;   // disabled in the table: never offered
    if (UPGRADE_DEFS[static_cast<int>(id)].active) return false;          // actives come from the run-start pick (and can still be levelled up)
    int cap = UPGRADE_DEFS[static_cast<int>(id)].cap;
    if (cap == 0) return true;
    return upgradeCounts[static_cast<int>(id)] < cap;
}

// Upgrades you own that have levels (enum order); shown on the upgrade screen (view only - you level them up through the offers)
static std::vector<UpgradeID> ownedUpgrades(const std::array<int, UPGRADE_COUNT>& counts) {
    std::vector<UpgradeID> out;
    for (int i = 0; i < UPGRADE_COUNT; ++i) {
        UpgradeID id = static_cast<UpgradeID>(i);
        if (!UPGRADE_DEFS[i].enabled) continue;
        if (counts[i] > 0 && UPGRADE_DEFS[i].cap > 0) out.push_back(id);
    }
    return out;
}

// Level-up options: 5 random upgrades + a permanent 6th option: regen.
// The random pool holds every upgrade that can still be taken - new ones AND ones you already own that are not maxed yet.
void Game::buildChoices() {
    UpgradeID bonus = UpgradeID::HP_REGEN;   // the 6th card is always regen (greyed out once it is maxed)

    std::vector<UpgradeID> pool;
    for (int i = 0; i < UPGRADE_COUNT; ++i) {
        UpgradeID id = static_cast<UpgradeID>(i);
        if (id == bonus) continue;           // the 6th card covers it
        if (!upgradeAvailable(id)) continue; // disabled, an active ability, or already maxed
        pool.push_back(id);
    }
    if (gPowerArmed) {   // Power Draw: prefer upgrades that can actually take 2 levels
        std::vector<UpgradeID> dbl;
        for (UpgradeID id : pool) if (powerDoubles(upgradeCounts, id)) dbl.push_back(id);
        if (dbl.size() >= 5) pool = dbl;
    }
    for (int i = (int)pool.size() - 1; i > 0; --i) {
        int j = dropRand(i + 1);
        std::swap(pool[i], pool[j]);
    }
    newCount = std::min(5, static_cast<int>(pool.size()));
    for (int s2 = 0; s2 < 5; ++s2)
        currentChoices[s2] = (s2 < (int)pool.size()) ? pool[s2] : UpgradeID::HP_MAX;
    currentChoices[5] = bonus;
}

// The quick-pick cards on the right are gone. Only [4] is used: the always-visible
// "[U] upgrades" badge in the top-right corner. [0]-[3] stay empty (zero-size).
std::array<sf::FloatRect, 5> Game::getChoiceCardRects() const {
    std::array<sf::FloatRect, 5> rects{};
    rects[4] = sf::FloatRect(sf::Vector2f(static_cast<float>(LW) - BADGE_RIGHT_MARGIN, BADGE_Y), sf::Vector2f(BADGE_W, BADGE_H));
    return rects;
}

// ── Upgrade screen (opaque, pauses the game) ─────────────────────────────────
int Game::upgradeScreenNewCount() const {
    return (isChoosing && pendingUpgradeCount > 0) ? newCount + 1 : 0;
}

std::vector<UpgradeID> Game::upgradeScreenItems() const {
    std::vector<UpgradeID> items;
    if (isChoosing && pendingUpgradeCount > 0) {
        for (int i = 0; i < newCount; ++i) items.push_back(currentChoices[i]);
        items.push_back(currentChoices[5]);
    }
    int nNew = static_cast<int>(items.size());
    for (UpgradeID id : ownedUpgrades(upgradeCounts)) {
        bool dup = false;
        for (int i = 0; i < nNew; ++i) if (items[i] == id) { dup = true; break; }
        if (!dup) items.push_back(id);
    }
    return items;
}

std::vector<sf::FloatRect> Game::getUpgradeScreenRects() const {
    std::vector<UpgradeID> items = upgradeScreenItems();
    int newN = upgradeScreenNewCount();
    const int COLS = UPSCREEN_COLS;
    const float W = UPSCREEN_CARD_W, H = UPSCREEN_CARD_H, GX = UPSCREEN_GAP_X, GY = UPSCREEN_GAP_Y;
    float x0 = (static_cast<float>(LW) - (COLS * W + (COLS - 1) * GX)) * 0.5f, y0 = UPSCREEN_Y;
    // The offers (6 cards) go first: one row if the grid is wide enough, otherwise two rows of 3, centred.
    const int offerCols = (newN <= COLS) ? std::max(1, newN) : (newN + 1) / 2;
    const int offerRows = (newN > 0) ? (newN + offerCols - 1) / offerCols : 0;
    const float offerShift = (COLS - offerCols) * (W + GX) * 0.5f;
    std::vector<sf::FloatRect> rects;
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        float px, row;
        if (i < newN) { px = x0 + offerShift + (i % offerCols) * (W + GX); row = static_cast<float>(i / offerCols); }
        else { int j = i - newN; px = x0 + (j % COLS) * (W + GX); row = static_cast<float>(offerRows + j / COLS); }
        if (static_cast<int>(row) >= UPSCREEN_MAX_ROWS) break;
        rects.push_back(sf::FloatRect(sf::Vector2f(px, y0 + row * (H + GY)), sf::Vector2f(W, H)));
    }
    return rects;
}

void Game::toggleUpgradeScreen() {
    if (classic || isDead || isDrafting || isPaused) return;   // classic has no upgrades
    isUpgradeScreen = !isUpgradeScreen;
    upgradeCursor = 0;
    sfx(SND_UI, 70.f);
}

void Game::upgradeScreenMove(int dx, int dy) {
    std::vector<sf::FloatRect> rects = getUpgradeScreenRects();
    if (rects.empty()) return;
    upgradeCursor = std::clamp(upgradeCursor, 0, static_cast<int>(rects.size()) - 1);
    sf::Vector2f c = rects[upgradeCursor].position + rects[upgradeCursor].size * 0.5f;
    int best = -1;
    float bestScore = 1e9f;
    for (int i = 0; i < static_cast<int>(rects.size()); ++i) {
        if (i == upgradeCursor) continue;
        sf::Vector2f d = rects[i].position + rects[i].size * 0.5f - c;
        if (dx > 0 && d.x <= 1.f) continue;
        if (dx < 0 && d.x >= -1.f) continue;
        if (dy > 0 && d.y <= 1.f) continue;
        if (dy < 0 && d.y >= -1.f) continue;
        float score = (dx != 0) ? (std::abs(d.x) + 3.f * std::abs(d.y)) : (std::abs(d.y) + 3.f * std::abs(d.x));
        if (score < bestScore) { bestScore = score; best = i; }
    }
    if (best >= 0) { upgradeCursor = best; sfx(SND_UI, 50.f); }
}

void Game::upgradeScreenPick() {
    if (!(isChoosing && pendingUpgradeCount > 0)) return;     // view only when nothing is ready
    if (upgradeCursor < 0 || upgradeCursor >= upgradeScreenNewCount()) return;   // only the offered cards can be picked; owned upgrades are view only
    std::vector<UpgradeID> items = upgradeScreenItems();
    if (upgradeCursor < 0 || upgradeCursor >= static_cast<int>(items.size())) return;
    UpgradeID id = items[upgradeCursor];
    int idx = static_cast<int>(id);
    if (UPGRADE_DEFS[idx].cap > 0 && upgradeCounts[idx] >= UPGRADE_DEFS[idx].cap) return;   // maxed: greyed out

    resolveChoice(id);

    int n = static_cast<int>(upgradeScreenItems().size());
    upgradeCursor = std::clamp(upgradeCursor, 0, std::max(0, n - 1));
    if (pendingUpgradeCount <= 0) isUpgradeScreen = false;     // nothing left to spend
}

void Game::upgradeScreenClick(sf::Vector2f p) {
    std::vector<sf::FloatRect> rects = getUpgradeScreenRects();
    for (int i = 0; i < static_cast<int>(rects.size()); ++i)
        if (rects[i].contains(p)) { upgradeCursor = i; upgradeScreenPick(); break; }
}

void Game::applyUpgrade(UpgradeID id) {
    int idx = static_cast<int>(id);
    upgradeCounts[idx]++;
    switch (id) {
    case UpgradeID::HEAL_10:
        player.hp = std::min(player.maxHp, player.hp + HEAL_AMOUNT); break;
    case UpgradeID::HP_MAX:
        player.maxHp += HP_MAX_STEP; break;   // max HP only - no healing
    case UpgradeID::SHIELD:
        shieldActive = true; shieldRecharge = 0.f; break;
    case UpgradeID::LAST_STAND:
        lastStandUsed = false; break;
    case UpgradeID::SHRINK: {
        sf::Vector2f oldSize = player.shape.getSize();
        sf::Vector2f newSize = oldSize * SHRINK_SCALE;
        sf::Vector2f oldPos = player.shape.getPosition();
        player.shape.setPosition(oldPos + (oldSize - newSize) * 0.5f);
        player.shape.setSize(newSize);
        break;
    }
    default: break;
    }
}

void Game::pickUpgrade(UpgradeID id) {
    int levels = 1;
    if (gPowerArmed && powerDoubles(upgradeCounts, id)) { levels = 2; gPowerArmed = false; }
    for (int i = 0; i < levels; ++i) applyUpgrade(id);
    if (id == UpgradeID::POWER_DRAW) gPowerArmed = true;
}

void Game::resolveChoice(UpgradeID id) {
    pickUpgrade(id);
    sfx(SND_PICK, 90.f);
    pendingUpgradeCount = std::max(0, pendingUpgradeCount - 1);
    if (pendingUpgradeCount > 0) {
        buildChoices();     // next queued pick, fresh options
        isChoosing = true;
    }
    else {
        isChoosing = false;
    }
}

// opt 1-5: the random offers, 6: the permanent regen card, 7: open the upgrade screen
void Game::handleChoice(int opt) {
    if (isDead || isPaused || isUpgradeScreen) return;
    if (opt == 7) { toggleUpgradeScreen(); return; }
    if (!isChoosing || pendingUpgradeCount <= 0) return;
    if (opt >= 1 && opt <= newCount)  resolveChoice(currentChoices[opt - 1]);
    else if (opt == 6) {   // regen - unavailable once it is maxed
        const int ri = static_cast<int>(UpgradeID::HP_REGEN);
        if (upgradeCounts[ri] < UPGRADE_DEFS[ri].cap) resolveChoice(currentChoices[5]);
    }
}

std::array<sf::FloatRect, 8> Game::getDraftCardRects() const {
    std::array<sf::FloatRect, 8> rects;
    if (draftStage == 0) {   // 4 x 2 grid for the 8 active abilities
        const float CARD_W = DRAFT_ACTIVE_W, CARD_H = DRAFT_ACTIVE_H, GAP_X = DRAFT_ACTIVE_GAP_X, GAP_Y = DRAFT_ACTIVE_GAP_Y;
        float x0 = (static_cast<float>(LW) - (CARD_W * DRAFT_ACTIVE_COLS + GAP_X * (DRAFT_ACTIVE_COLS - 1))) * 0.5f;
        float y0 = DRAFT_ACTIVE_Y;
        for (int i = 0; i < 8; ++i) {
            int col = i % DRAFT_ACTIVE_COLS, row = i / DRAFT_ACTIVE_COLS;
            rects[i] = sf::FloatRect(
                sf::Vector2f(x0 + col * (CARD_W + GAP_X), y0 + row * (CARD_H + GAP_Y)),
                sf::Vector2f(CARD_W, CARD_H));
        }
    }
    else {                   // 3 x 2 grid for the 6 random upgrades
        const float CARD_W = DRAFT_PICK_W, CARD_H = DRAFT_PICK_H, GAP_X = DRAFT_PICK_GAP_X, GAP_Y = DRAFT_PICK_GAP_Y;
        float x0 = (static_cast<float>(LW) - (CARD_W * DRAFT_PICK_COLS + GAP_X * (DRAFT_PICK_COLS - 1))) * 0.5f;
        float y0 = DRAFT_PICK_Y;
        for (int i = 0; i < 6; ++i) {
            int col = i % DRAFT_PICK_COLS, row = i / DRAFT_PICK_COLS;
            rects[i] = sf::FloatRect(
                sf::Vector2f(x0 + col * (CARD_W + GAP_X), y0 + row * (CARD_H + GAP_Y)),
                sf::Vector2f(CARD_W, CARD_H));
        }
        rects[6] = sf::FloatRect();
        rects[7] = sf::FloatRect();
    }
    return rects;
}

void Game::handleDraft(int opt) {
    if (!isDrafting) return;
    int slot = opt - 1;

    if (draftStage == 0) {   // choose ONE active ability for this run
        if (slot < 0 || slot >= 8) return;
        pickUpgrade(DRAFT_ACTIVES[slot]);
        sfx(SND_PICK, 90.f);

        std::vector<UpgradeID> pool;   // then 6 random (non-active) upgrades, pick 2
        for (int i = 0; i < UPGRADE_COUNT; ++i) {
            UpgradeID id = static_cast<UpgradeID>(i);
            if (id != UpgradeID::HEAL_10 && upgradeAvailable(id)) pool.push_back(id);
        }
        for (int i = static_cast<int>(pool.size()) - 1; i > 0; --i)
            std::swap(pool[i], pool[dropRand(i + 1)]);
        for (int s2 = 0; s2 < 6; ++s2)
            draftChoices[s2] = pool[s2 % pool.size()];
        draftTaken.fill(false);
        draftPicksLeft = 2;
        draftStage = 1;
        return;
    }

    if (slot < 0 || slot > 5 || draftTaken[slot]) return;
    draftTaken[slot] = true;
    pickUpgrade(draftChoices[slot]);
    sfx(SND_PICK, 90.f);
    if (--draftPicksLeft <= 0) {
        isDrafting = false;
        if (musicLoaded) music.play();
    }
}

// "id:level,id:level" for the leaderboard (free +HP picks are left out)
std::string Game::upgradeSummary() const {
    std::string out;
    for (int i = 0; i < UPGRADE_COUNT; ++i) {
        if (upgradeCounts[i] <= 0 || UPGRADE_DEFS[i].cap == 0) continue;
        if (!out.empty()) out += ',';
        out += std::to_string(i) + ":" + std::to_string(upgradeCounts[i]);
    }
    return out;
}

void Game::gainUpgradesFromCharge() {
    while (charge >= 100.f) {
        charge -= 100.f;
        pendingUpgradeCount++;
    }
    if (pendingUpgradeCount > 0 && !isChoosing) {
        buildChoices();
        isChoosing = true;
        sfx(SND_READY, 80.f);
    }
}