// upgrade_data.cpp - the upgrade tooltips as DATA
// One table says, for every upgrade, which numbers change with its level (a "stat row") and which
// plain-text lines explain it (a "note"). Every number comes from tuning.h - the same constants the
// gameplay code uses - so the upgrade screen and the balance cannot drift apart.
#include "game_internal.h"

// ── Upgrade screen: the exact numbers of what an upgrade changes ──────────────
static std::string fnum(float v) {
    char b[32]; std::snprintf(b, sizeof b, "%.2f", v);
    std::string s = b;
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}
// "label: 3.5s -> 2.5s"  ("label: 3.5s at level 1" before you own it, "(max)" once maxed)
static std::string levelRow(const char* label, const float* a, int lvl, int cap, const char* unit, float mul = 1.f) {
    auto f = [&](int l) { return fnum(a[std::min(std::max(l, 1), 3) - 1] * mul) + unit; };
    std::string s = std::string(label) + ": ";
    if (lvl <= 0) return s + f(1) + " at level 1";
    if (cap > 0 && lvl >= cap) return s + f(lvl) + " (max)";
    return s + f(lvl) + "  ->  " + f(lvl + 1);
}
// Up to 3 short lines describing an upgrade. Every number comes from tuning.h - the same
// constants the gameplay code uses - so tooltips and balance cannot drift apart.

struct StatRow {
    const char* label;
    const float* values;      // value per level (3 entries)
    const char* unit;
    float       mul = 1.f;    // display multiplier (0.5 -> 50 %)
};
struct UpgradeInfo {
    std::vector<StatRow>     stats;   // shown as "label: now -> next"
    std::vector<std::string> notes;   // plain explanatory lines
};

static std::array<UpgradeInfo, UPGRADE_COUNT> buildUpgradeTable() {
    std::array<UpgradeInfo, UPGRADE_COUNT> t{};
    auto I = [&](UpgradeID id) -> UpgradeInfo& { return t[static_cast<int>(id)]; };
    auto N = [](float v) { return fnum(v); };
    I(UpgradeID::DODGE_ROLL).stats = { { "Cooldown", DODGE_COOLS, "s" } };
    I(UpgradeID::DODGE_ROLL).notes = {
        "Dash: " + N(DODGE_SPEED * DODGE_TIME) + "px in " + N(DODGE_TIME) + "s toward your movement keys",
        "You are invincible while rolling" };
    I(UpgradeID::PHASE_STEP).stats = { { "Cooldown after teleporting", STEP_COOLS, "s" } };
    I(UpgradeID::PHASE_STEP).notes = {
        "1st press marks a spot (no cooldown), 2nd press jumps back to it" };
    I(UpgradeID::BULLET_TIME).stats = { { "Duration", BT_DURATIONS, "s" }, { "Cooldown", BT_COOLS, "s" } };
    I(UpgradeID::BULLET_TIME).notes = {
        "Shots and lasers run at " + N(BULLET_TIME_SCALE * 100.f) + "% speed, you stay at 100%" };
    I(UpgradeID::SACRIFICE).stats = { { "Charge gained", SAC_CHARGE, "%" } };
    I(UpgradeID::SACRIFICE).notes = {
        "Costs " + N(static_cast<float>(SACRIFICE_HP_COST)) + " max HP and heals " + N(static_cast<float>(SACRIFICE_HEAL)) + " HP now (needs max HP above " + N(static_cast<float>(SACRIFICE_HP_COST)) + ")",
        "100% charge = one level-up" };
    I(UpgradeID::CLEAR).stats = { { "Cooldown", CLEAR_CDS, "s" } };
    I(UpgradeID::CLEAR).notes = {
        "Wipes every shot, laser, mine and warning on screen" };
    I(UpgradeID::MIRROR).stats = { { "Duration", MIRROR_DUR, "s" }, { "Cooldown", MIRROR_CDS, "s" } };
    I(UpgradeID::MIRROR).notes = {
        "Shots that touch you are reflected away" };
    I(UpgradeID::VANISH).stats = { { "Duration", VANISH_DUR, "s" }, { "Cooldown", VANISH_CDS, "s" } };
    I(UpgradeID::VANISH).notes = {
        "Untouchable, move at " + N(VANISH_MOVE_MUL * 100.f) + "% speed; aimed + homing shots miss you" };
    I(UpgradeID::ADAPTIVE).notes = {
        "The first hit of every phase deals " + N(static_cast<float>(ADAPTIVE_FIRST_MAX_DMG)) + " damage at most",
        "Every other hit does normal damage" };
    I(UpgradeID::BULWARK).notes = {
        "Shots deal +" + N(static_cast<float>(BULWARK_EXTRA_DMG)) + " damage (walls and slabs excluded)",
        "Slow zones are ignored, slabs crush you for 1 instead of pushing",
        "Panic and Last Frame trigger at 1 HP higher" };
    I(UpgradeID::BURST).stats = { { "Clears shots within", BURST_R, "px" }, { "Cooldown", BURST_CDS, "s" } };
    I(UpgradeID::BURST).notes = {
        "When you take a hit, a shockwave clears the shots around you",
        "The cooldown starts when it fires" };
    I(UpgradeID::MOMENTUM).stats = { { "Max combo", MOMENTUM_MAX_STACKS, "" } };
    I(UpgradeID::MOMENTUM).notes = {
        "+" + N(MOMENTUM_PER_STACK * 100.f) + "% orb charge per combo step",
        "One step every " + N(MOMENTUM_STEP_TIME) + "s without a hit; a hit resets it" };
    I(UpgradeID::DIMENSIONAL).notes = {
        "Walls wrap you around to the opposite side",
        "Touching a wall costs nothing" };
    I(UpgradeID::GLASS).notes = {
        "Every hit deals x" + N(static_cast<float>(GLASS_DMG_MUL)) + " damage (walls too)",
        "Every orb gives x" + N(GLASS_ORB_MUL) + " charge" };
    I(UpgradeID::GRAZE).stats = { { "Heal chance per graze", GRAZE_HEAL_CHANCE, "%" } };
    I(UpgradeID::GRAZE).notes = {
        "Graze = a shot within " + N(GRAZE_MARGIN) + "px of you (once per " + N(GRAZE_COOLDOWN) + "s), heals 1 HP",
        "No healing during BLIGHT" };
    I(UpgradeID::HEAL_10).notes = {
        "Heals " + N(static_cast<float>(HEAL_AMOUNT)) + " HP right now (up to your max HP)" };
    I(UpgradeID::HP_MAX).notes = {
        "+" + N(static_cast<float>(HP_MAX_STEP)) + " max HP (does not heal you)" };
    I(UpgradeID::HP_REGEN).stats = { { "Regen: 1 HP every", REGEN_INTERVALS, "s" } };
    I(UpgradeID::HP_REGEN).notes = {
        "Without it you still regen 1 HP every " + N(REGEN_BASE_INTERVAL) + "s",
        N(REGEN_SLOW_MUL) + "x slower if you get hurt meanwhile, none in BLIGHT" };
    I(UpgradeID::INVISIBLE).stats = { { "Hidden for", INVIS_DUR, "s" }, { "Every", INVIS_PERIOD, "s" } };
    I(UpgradeID::INVISIBLE).notes = {
        "Aimed + homing shots and aimed lasers miss you" };
    I(UpgradeID::LAST_FRAME).stats = { { "Game speed when one hit from death", LASTFRAME_SCALE, "%", 100.f } };
    I(UpgradeID::LAST_STAND).notes = {
        "Survive one lethal hit with 1 HP (also starts a phase change)",
        "Taking another level re-arms it" };
    I(UpgradeID::LUCKY).stats = { { "Chance to negate a hit", LUCKY_CHANCE, "%" } };
    I(UpgradeID::ORB_CHARGE).stats = { { "Charge per orb", ORB_CHARGE_PER_ORB, "%" } };
    I(UpgradeID::ORB_CHARGE).notes = {
        "Base is " + N(ORB_CHARGE_BASE) + "% (" + N(100.f / ORB_CHARGE_BASE) + " orbs = one level-up)" };
    I(UpgradeID::ORB_MAGNET).stats = { { "Pull field (half-size)", ORB_MAGNET_R, "px" } };
    I(UpgradeID::ORB_MAGNET).notes = {
        "Orbs inside the field drift toward you at " + N(ORB_PULL_SPEED) + "px/s" };
    I(UpgradeID::PANIC).notes = {
        "When one hit from death your active ability fires by itself" };
    I(UpgradeID::PHASE_SIGHT).stats = { { "Invincible during the last", PS_DURATIONS, "s" } };
    I(UpgradeID::PHASE_SIGHT).notes = {
        "of every phase (the " + N(PHASE_TRANSITION_LEN) + "s phase change counts toward it)" };
    I(UpgradeID::POWER_DRAW).notes = {
        "Your next upgrade gains 2 levels instead of 1",
        "Only if it has room, otherwise it stays armed" };
    I(UpgradeID::RESILIENCE).stats = { { "Invincible after a hit", RES_INV, "s" } };
    I(UpgradeID::RESILIENCE).notes = {
        "Base is " + N(BASE_INVULN_TIME) + "s" };
    I(UpgradeID::SCATTER).stats = { { "Total value of the 3 orbs", SCATTER_VALUE, "x" } };
    I(UpgradeID::SCATTER).notes = {
        "Every orb spawns as " + N(static_cast<float>(SCATTER_ORBS)) + " smaller orbs instead of one",
        "Each is worth a third of the total" };
    I(UpgradeID::SCAVENGER).notes = {
        "Missed orbs shrink instead of vanishing",
        "They never despawn, but give less charge" };
    I(UpgradeID::SHIELD).stats = { { "Recharge if you stay unhurt", SHIELD_SHORT, "s" }, { "Recharge if hurt meanwhile", SHIELD_LONG, "s" } };
    I(UpgradeID::SHIELD).notes = {
        "Blocks one hit completely" };
    I(UpgradeID::SHRINK).notes = {
        "You become " + N((1.f - SHRINK_SCALE) * 100.f) + "% smaller (hitbox too)" };
    I(UpgradeID::SLOW_AURA).stats = { { "Aura size (half-width)", AURA_R, "px" }, { "Shot speed inside the aura", AURA_MUL, "%", 100.f } };
    I(UpgradeID::TIME_BUFFER).stats = { { "Slow-down after a hit", BUFFER_DUR, "s" } };
    I(UpgradeID::TIME_BUFFER).notes = {
        "Game runs at " + N(BUFFER_SCALE * 100.f) + "% speed during it" };
    I(UpgradeID::STIM).stats = { { "Duration", STIM_DUR, "s" }, { "Cooldown", STIM_CDS, "s" }, { "Move speed", STIM_SPEED, "%", 100.f } };
    I(UpgradeID::STIM).notes = {
        "Heals " + N(static_cast<float>(STIM_HEAL)) + " HP now (up to your max HP)",
        "When it ends you lose " + N(static_cast<float>(STIM_COST)) + " HP (never below 1)",
        "Orbs are worth " + N(STIM_ORB_MUL * 100.f) + "% while it lasts" };
    I(UpgradeID::ABSORB).stats = { { "Cooldown after use", ABSORB_COOLS, "s" }, { "Invincible after absorbing", ABSORB_IFRAMES, "s" } };
    I(UpgradeID::ABSORB).notes = {
        "Press to arm it: it stays armed until it absorbs ONE hit, healing you for its damage" };
    return t;
}

// Up to 3 short lines for the upgrade screen: the stat rows first, then the notes.
std::vector<std::string> upgradeChangeLines(UpgradeID id, int lvl, int cap) {
    static const std::array<UpgradeInfo, UPGRADE_COUNT> table = buildUpgradeTable();
    const UpgradeInfo& info = table[static_cast<int>(id)];
    std::vector<std::string> L;
    for (const StatRow& s : info.stats) L.push_back(levelRow(s.label, s.values, lvl, cap, s.unit, s.mul));
    for (const std::string& n : info.notes) L.push_back(n);
    return L;
}