#pragma once
// ── HUD and menu-card layout ─────────────────────────────────────────────────────────────
// Positions and sizes of the on-screen elements, in game coordinates (the game is LW x LH).
// Colours come from the palette (style.h); timings of the death sequence are in tuning.h.

// ── Upgrade badge (top right, always visible) ──
inline constexpr float BADGE_RIGHT_MARGIN = 108.f;    // badge x = LW - this
inline constexpr float BADGE_Y = 56.f;
inline constexpr float BADGE_W = 100.f, BADGE_H = 44.f;
inline constexpr float BADGE_POP_GROW = 5.f;          // how much the panel grows when the count changes
inline constexpr float BADGE_NUM_X = 22.f, BADGE_NUM_Y = 17.f;   // big number centre (ready state)
inline constexpr float BADGE_NUM_SIZE = 26.f;
inline constexpr float BADGE_TEXT_X = 42.f;           // "UPGRADES / READY" column
inline constexpr float BADGE_LINE1_Y = 7.f, BADGE_LINE2_Y = 18.f, BADGE_HINT_Y = 32.f;
inline constexpr float BADGE_IDLE_TITLE_Y = 6.f, BADGE_BAR_Y = 22.f, BADGE_PERCENT_Y = 30.f;
inline constexpr float BADGE_BAR_MARGIN = 8.f, BADGE_BAR_H = 4.f;

// ── Score (top right) ──
inline constexpr float SCORE_RIGHT_MARGIN = 8.f;
inline constexpr float SCORE_LABEL_Y = 5.f;
inline constexpr float SCORE_NUMBER_Y = 12.f;
inline constexpr float SCORE_NUMBER_SIZE = 34.f;
inline constexpr float SCORE_OUTLINE = 2.f;           // thickness of the dark outline around the digits
inline constexpr float SCORE_BAR_W = 110.f, SCORE_BAR_Y = 48.f, SCORE_BAR_H = 4.f;
inline constexpr float SCORE_SWEEP_W = 34.f;          // width of the bright sweep across the bar
inline constexpr float SCORE_POP_ZOOM = 0.28f;        // digits grow by this much at a milestone
inline constexpr float SCORE_BANNER_Y = 96.f, SCORE_BANNER_RISE = 26.f, SCORE_BANNER_ZOOM = 1.6f;

// ── Death sequence ──
inline constexpr float DEATH_DIM_TIME = 0.9f;         // the frozen frame darkens over this long
inline constexpr int   DEATH_DIM_ALPHA = 150;
inline constexpr float DEATH_SHARD_SIZE = 2.5f;

// ── Pre-game draft cards ──
inline constexpr int   DRAFT_ACTIVE_COLS = 4;
inline constexpr float DRAFT_ACTIVE_W = 128.f, DRAFT_ACTIVE_H = 74.f, DRAFT_ACTIVE_GAP_X = 12.f, DRAFT_ACTIVE_GAP_Y = 12.f, DRAFT_ACTIVE_Y = 84.f;
inline constexpr int   DRAFT_PICK_COLS = 3;
inline constexpr float DRAFT_PICK_W = 150.f, DRAFT_PICK_H = 74.f, DRAFT_PICK_GAP_X = 18.f, DRAFT_PICK_GAP_Y = 14.f, DRAFT_PICK_Y = 88.f;

// ── Upgrade screen grid ──
inline constexpr int   UPSCREEN_COLS = 6;
inline constexpr int   UPSCREEN_MAX_ROWS = 5;
inline constexpr float UPSCREEN_CARD_W = 92.f, UPSCREEN_CARD_H = 52.f, UPSCREEN_GAP_X = 6.f, UPSCREEN_GAP_Y = 6.f;
inline constexpr float UPSCREEN_Y = 54.f;
inline constexpr float UPSCREEN_DETAIL_Y = 341.f;     // the "what changes" panel at the bottom
inline constexpr float UPSCREEN_HINT_Y = 389.f;

// ── Active ability recharge bar (right above the HP bar) ──
inline constexpr float ACTIVEBAR_W = 150.f, ACTIVEBAR_H = 10.f, ACTIVEBAR_Y = 364.f;