#include "menu.h"
#include "constants.h"
#include "keybinds.h"
#include "icons.h"
#include "style.h"
#include "assets.h"
#include "phase_data.h"
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <string>

// ── Colour palette ────────────────────────────────────────────────────────────
static const sf::Color BG = pal::c(8, 8, 18);
static const sf::Color DIM = pal::c(80, 80, 100);
static const sf::Color SUBTLE = pal::c(40, 40, 55);
static const sf::Color TEXT_MAIN = pal::c(220, 220, 235);
static const sf::Color TEXT_DIM = pal::c(130, 130, 155);
static const sf::Color GOLD = pal::c(255, 210, 60);

// Phase colours, names and descriptions come from the shared phase table (phase_data.h)
struct PhaseColProxy { const sf::Color& operator[](int i) const { return PHASES[i].color; } };
struct PhaseNameProxy { const char* operator[](int i) const { return PHASES[i].name; } };
struct PhaseDescProxy { const char* operator[](int i) const { return PHASES[i].desc; } };
static const PhaseColProxy  PHASE_COL;
static const PhaseNameProxy PHASE_NAME;
static const PhaseDescProxy PHASE_DESC;

// Display order: a colour progression (red > orange > yellow > green > dark green > cyan >
// dark blue > purple > pink > white). Values are phase indices (the PhaseType order), so
// the game logic, scores file and leaderboards are unaffected - this only changes the lists.
static const int* const PHASE_ORDER = PHASE_DISPLAY_ORDER;   // colour-progression order (phase_data.h)
static bool isPlaceholderPhase(int p) { return !PHASES[p].playable; }   // a phase with playable = false is a placeholder

// list position (0 = ALL PHASES, 1..10 = phases in display order)  <->  board index (0..10)
static int boardAtPos(int pos) { return pos <= 0 ? 0 : PHASE_ORDER[pos - 1] + 1; }
static int posOfBoard(int board) {
    if (board <= 0) return 0;
    for (int k = 0; k < 10; ++k) if (PHASE_ORDER[k] == board - 1) return k + 1;
    return 0;
}

// ── Constructor ───────────────────────────────────────────────────────────────

Menu::Menu() {}

bool Menu::loadFont(const std::string& path) {
    fontLoaded = assets::openFont(font, assets::RES_FONT, path);   // from inside the exe
    return fontLoaded;
}

// ── Helpers ───────────────────────────────────────────────────────────────────

void Menu::drawText(sf::RenderWindow& win, const std::string& str,
    sf::Vector2f pos, unsigned int size, sf::Color col) const {
    if (!fontLoaded) return;
    ui::text(win, font, str, pos.x, pos.y, static_cast<float>(size), col);   // shared text style
}

void Menu::drawPanel(sf::RenderWindow& win,
    sf::Vector2f pos, sf::Vector2f sz, sf::Color col) const {
    sf::RectangleShape r(sz);
    r.setPosition(pos);
    r.setFillColor(sf::Color(col.r, col.g, col.b, 18));
    r.setOutlineColor(sf::Color(col.r, col.g, col.b, 55));
    r.setOutlineThickness(1.f);
    win.draw(r);
}

sf::Color Menu::cycleColor() const {
    // Smoothly cycle through the 4 phase colours every 16 seconds
    float  cycle = std::fmod(borderAnim * 0.25f, 4.f);   // 0 – 4
    int    c0 = static_cast<int>(cycle) % 4;
    int    c1 = (c0 + 1) % 4;
    float  t = cycle - static_cast<int>(cycle);       // 0–1 lerp

    const sf::Color& A = PHASE_COL[c0];
    const sf::Color& B = PHASE_COL[c1];
    return sf::Color(
        static_cast<uint8_t>(A.r + (B.r - A.r) * t),
        static_cast<uint8_t>(A.g + (B.g - A.g) * t),
        static_cast<uint8_t>(A.b + (B.b - A.b) * t));
}

// ── Event handling ────────────────────────────────────────────────────────────

void Menu::handleControls(const sf::Event& ev) {
    const auto* kp = ev.getIf<sf::Event::KeyPressed>();
    if (!kp) return;

    if (ctlCapturing) {
        if (kp->code == sf::Keyboard::Key::Escape) { ctlCapturing = false; uiBlip = true; return; }
        if (keys::reserved(kp->code)) {
            ctlMsg = "THAT KEY IS RESERVED";
            ctlMsgTimer = 1.8f;
            return;
        }
        keys::set(ctlSel, kp->code);
        ctlCapturing = false;
        ctlMsg = "";
        uiBlip = true;
        return;
    }

    switch (kp->code) {
    case sf::Keyboard::Key::Up:
        ctlSel = (ctlSel + ACT_COUNT - 1) % ACT_COUNT; uiBlip = true; break;
    case sf::Keyboard::Key::Down:
        ctlSel = (ctlSel + 1) % ACT_COUNT; uiBlip = true; break;
    case sf::Keyboard::Key::Enter:
        ctlCapturing = true; ctlMsg = ""; uiBlip = true; break;
    case sf::Keyboard::Key::Backspace:
    case sf::Keyboard::Key::Delete:
        keys::resetOne(ctlSel); uiBlip = true; break;
    case sf::Keyboard::Key::R:
        keys::resetAll(); ctlMsg = "ALL CONTROLS RESET"; ctlMsgTimer = 1.8f; uiBlip = true; break;
    case sf::Keyboard::Key::Escape:
    case sf::Keyboard::Key::Tab:
        inControls = false; uiBlip = true; break;
    default: break;
    }
}

// ── New-run screen ────────────────────────────────────────────────────────────
// Rows: MODE (modern / classic), PHASES (all / single), SEED (random / typed), PACIFIST (off / on), START.
// Choosing "single phase" opens a list where the phase is picked.
static const int MODE_ROWS = 5;
static const int ROW_MODE = 0, ROW_PHASES = 1, ROW_SEED = 2, ROW_PACIFIST = 3, ROW_START = 4;

MenuAction Menu::handleModeSelect(const sf::Event& ev) {
    if (const auto* te = ev.getIf<sf::Event::TextEntered>()) {   // typing a seed (hex digits only)
        if (!ui::phasePicker && ui::modeRow == ROW_SEED && ui::seedMode == 1 && ui::customSeed.size() < 6) {
            const unsigned u = te->unicode;
            if ((u >= '0' && u <= '9') || (u >= 'a' && u <= 'f') || (u >= 'A' && u <= 'F')) {
                ui::customSeed += static_cast<char>(u >= 'a' ? u - 32 : u);
                uiBlip = true;
            }
        }
        return MenuAction::NONE;
    }
    const auto* kp = ev.getIf<sf::Event::KeyPressed>();
    if (!kp) return MenuAction::NONE;

    if (ui::phasePicker) {   // the phase list for a single-phase run
        const int N = 10;
        switch (kp->code) {
        case sf::Keyboard::Key::Up:   modeSel = (modeSel + N - 1) % N; uiBlip = true; break;
        case sf::Keyboard::Key::Down: modeSel = (modeSel + 1) % N;     uiBlip = true; break;
        case sf::Keyboard::Key::Enter: {
            const int p = PHASE_ORDER[modeSel];
            if (isPlaceholderPhase(p)) { uiBlip = true; break; }   // placeholder phases are not playable
            ui::singlePhaseIdx = p; ui::singlePhase = true; ui::phasePicker = false; uiBlip = true;
            break;
        }
        case sf::Keyboard::Key::Escape: ui::phasePicker = false; uiBlip = true; break;
        default: break;
        }
        return MenuAction::NONE;
    }

    auto openPicker = [&]() {
        ui::phasePicker = true;
        modeSel = 0;
        for (int k = 0; k < 10; ++k) if (PHASE_ORDER[k] == ui::singlePhaseIdx) modeSel = k;
        uiBlip = true;
        };
    switch (kp->code) {
    case sf::Keyboard::Key::Up:   ui::modeRow = (ui::modeRow + MODE_ROWS - 1) % MODE_ROWS; uiBlip = true; break;
    case sf::Keyboard::Key::Down: ui::modeRow = (ui::modeRow + 1) % MODE_ROWS;              uiBlip = true; break;
    case sf::Keyboard::Key::Left:
    case sf::Keyboard::Key::Right:
    case sf::Keyboard::Key::Enter: {
        const bool left = kp->code == sf::Keyboard::Key::Left;
        switch (ui::modeRow) {
        case ROW_MODE:     ui::classic = !ui::classic; uiBlip = true; break;
        case ROW_PHASES:
            if (left) { ui::singlePhase = false; uiBlip = true; }   // back to cycling through every phase
            else openPicker();                                     // "single phase" first, then the phase
            break;
        case ROW_SEED:     ui::seedMode = 1 - ui::seedMode; uiBlip = true; break;
        case ROW_PACIFIST: ui::pacifist = !ui::pacifist; uiBlip = true; break;
        case ROW_START:
            if (kp->code != sf::Keyboard::Key::Enter) break;
            selectedMode = ui::singlePhase ? ui::singlePhaseIdx : -1;   // -1 = all phases
            boardView = selectedMode + 1;
            inModeSelect = false;
            return MenuAction::START;
        }
        break;
    }
    case sf::Keyboard::Key::Escape: inModeSelect = false; uiBlip = true; break;
    case sf::Keyboard::Key::Backspace:
        if (ui::modeRow == ROW_SEED && ui::seedMode == 1 && !ui::customSeed.empty()) { ui::customSeed.pop_back(); uiBlip = true; }
        break;
    default: break;
    }
    return MenuAction::NONE;
}

void Menu::drawModeSelect(sf::RenderWindow& win, const sf::View& view) {
    win.setView(view);
    sf::RectangleShape bg(sf::Vector2f((float)LW, (float)LH));
    bg.setFillColor(sf::Color(BG.r, BG.g, BG.b, static_cast<uint8_t>(ui::menuBackdropAlpha)));
    win.draw(bg);

    sf::Color bc = cycleColor();
    float pulse = std::sin(borderAnim * 2.1f) * 0.3f + 0.7f;
    sf::RectangleShape border(sf::Vector2f((float)LW - 4.f, (float)LH - 4.f));
    border.setPosition(sf::Vector2f(2.f, 2.f));
    border.setFillColor(sf::Color::Transparent);
    border.setOutlineColor(sf::Color(bc.r, bc.g, bc.b, static_cast<uint8_t>(160.f * pulse)));
    border.setOutlineThickness(3.f);
    win.draw(border);

    if (fontLoaded) {
        sf::Text title(font, ui::phasePicker ? "PICK A PHASE" : "NEW RUN", 30 * 4);
        title.setScale({ 0.25f, 0.25f });
        sf::FloatRect tb = title.getLocalBounds();
        title.setOrigin({ tb.position.x + tb.size.x * 0.5f, tb.position.y + tb.size.y * 0.5f });
        title.setPosition(sf::Vector2f((float)LW * 0.5f, 34.f));
        title.setFillColor(TEXT_MAIN);
        win.draw(title);
    }
    sf::RectangleShape rule(sf::Vector2f((float)LW - 40.f, 1.f));
    rule.setPosition(sf::Vector2f(20.f, 62.f));
    rule.setFillColor(sf::Color(bc.r, bc.g, bc.b, 60));
    win.draw(rule);

    auto highlight = [&](float y, float h) {
        sf::RectangleShape hi(sf::Vector2f((float)LW - 80.f, h));
        hi.setPosition(sf::Vector2f(40.f, y));
        hi.setFillColor(sf::Color(bc.r, bc.g, bc.b, 28));
        hi.setOutlineColor(sf::Color(bc.r, bc.g, bc.b, 120));
        hi.setOutlineThickness(1.f);
        win.draw(hi);
        };

    if (ui::phasePicker) {   // ── the phase list ───────────────────────────────────────────────
        const float TOP = 70.f, ROW_H = 24.f;
        for (int k = 0; k < 10; ++k) {
            const int p = PHASE_ORDER[k];
            const float y = TOP + k * ROW_H;
            const bool sel = (k == modeSel), soon = isPlaceholderPhase(p);
            if (sel) highlight(y, ROW_H - 2.f);
            sf::Color col = PHASE_COL[p];
            sf::RectangleShape pip(sf::Vector2f(8.f, 8.f));
            pip.setPosition(sf::Vector2f(52.f, y + 7.f));
            pip.setFillColor(col);
            win.draw(pip);
            sf::Color nameCol = sel ? col : sf::Color(col.r / 2 + 40, col.g / 2 + 40, col.b / 2 + 40);
            if (soon) nameCol.a = 120;
            drawText(win, PHASE_NAME[p], sf::Vector2f(72.f, y + 5.f), 12, nameCol);
            drawText(win, soon ? "coming soon - not playable yet" : PHASE_DESC[p], sf::Vector2f(210.f, y + 8.f), 8, sel ? TEXT_MAIN : TEXT_DIM);
        }
        drawText(win, "UP / DOWN - move     ENTER - choose     ESC - back", sf::Vector2f(40.f, 330.f), 8, TEXT_DIM);
    }
    else {                   // ── the five options ─────────────────────────────────────────────
        const float TOP = 72.f, ROW_H = 46.f;
        auto option = [&](float x, float y, const std::string& s, bool active, sf::Color on) {
            drawText(win, s, sf::Vector2f(x, y), 12, active ? on : DIM);
            if (active && fontLoaded) {   // a small underline marks the chosen value
                sf::RectangleShape u(sf::Vector2f(static_cast<float>(s.size()) * 7.4f, 2.f));
                u.setPosition(sf::Vector2f(x, y + 15.f));
                u.setFillColor(on);
                win.draw(u);
            }
            };
        const char* labels[MODE_ROWS] = { "MODE", "PHASES", "SEED", "PACIFIST", "" };
        for (int r = 0; r < MODE_ROWS; ++r) {
            const float y = TOP + r * ROW_H;
            const bool sel = (r == ui::modeRow);
            if (sel) highlight(y, ROW_H - 6.f);
            drawText(win, labels[r], sf::Vector2f(56.f, y + 8.f), 12, sel ? TEXT_MAIN : TEXT_DIM);
            std::string desc;
            const float VX = 190.f;
            switch (r) {
            case ROW_MODE:
                option(VX, y + 8.f, "MODERN", !ui::classic, GOLD);
                option(VX + 90.f, y + 8.f, "CLASSIC", ui::classic, pal::CYAN());
                desc = ui::classic ? "no abilities or upgrades at all - orbs are green and heal you a little"
                    : "the full game: an active ability, upgrades, orbs that charge level-ups";
                break;
            case ROW_PHASES: {
                option(VX, y + 8.f, "ALL PHASES", !ui::singlePhase, GOLD);
                const std::string sp = ui::singlePhase ? std::string("SINGLE: ") + PHASE_NAME[ui::singlePhaseIdx] : std::string("SINGLE PHASE");
                option(VX + 110.f, y + 8.f, sp, ui::singlePhase, ui::singlePhase ? PHASE_COL[ui::singlePhaseIdx] : GOLD);
                desc = ui::singlePhase ? "only the phase you picked (RIGHT / ENTER to pick another)"
                    : "cycle through every phase (RIGHT / ENTER on SINGLE PHASE to pick one)";
                break;
            }
            case ROW_SEED: {
                option(VX, y + 8.f, "RANDOM", ui::seedMode == 0, GOLD);
                const bool cursorOn = (static_cast<int>(borderAnim * 2.f) % 2) == 0;
                const std::string cs = ui::seedMode == 1
                    ? "CUSTOM [" + ui::customSeed + (ui::customSeed.size() < 6 && cursorOn && sel ? "_" : " ") + "]"
                    : std::string("CUSTOM");
                option(VX + 90.f, y + 8.f, cs, ui::seedMode == 1, GOLD);
                desc = ui::seedMode == 1 ? "type up to 6 hex digits (0-9, A-F): the same seed replays the same phases, orbs and attacks"
                    : "a new random seed every run";
                break;
            }
            case ROW_PACIFIST:
                option(VX, y + 8.f, "OFF", !ui::pacifist, GOLD);
                option(VX + 60.f, y + 8.f, "ON", ui::pacifist, pal::GREEN());
                desc = ui::pacifist ? "no health: you cannot die - a hit counter replaces it (scores are not saved)"
                    : "normal health";
                break;
            case ROW_START:
                drawText(win, "START RUN", sf::Vector2f((float)LW * 0.5f - 40.f, y + 8.f), 16, sel ? GOLD : TEXT_DIM);
                break;
            }
            if (!desc.empty()) drawText(win, desc, sf::Vector2f(56.f, y + 26.f), 8, sel ? TEXT_MAIN : SUBTLE);
        }
        drawText(win, "UP / DOWN - select     LEFT / RIGHT / ENTER - change     ESC - back", sf::Vector2f(40.f, 346.f), 8, TEXT_DIM);
    }
    if (fontLoaded)   // mute hint, top right (follows the key bindings)
        ui::text(win, font, ui::muted ? "MUTED  (" + keys::keyName(keys::get(Act::MUTE)) + ")" : keys::keyName(keys::get(Act::MUTE)) + " - mute",
            static_cast<float>(LW) - 12.f, 8.f, 8.f, ui::muted ? GOLD : TEXT_DIM, 2);
}

MenuAction Menu::handleEvent(const sf::Event& ev) {
    if (inControls) { handleControls(ev); return MenuAction::NONE; }
    if (inModeSelect) return handleModeSelect(ev);

    if (const auto* kp = ev.getIf<sf::Event::KeyPressed>()) {
        if (kp->code == sf::Keyboard::Key::Left || kp->code == sf::Keyboard::Key::Right) {   // cycle leaderboards
            int step = (kp->code == sf::Keyboard::Key::Right) ? 1 : ScoreManager::BOARD_COUNT - 1;
            boardView = boardAtPos((posOfBoard(boardView) + step) % ScoreManager::BOARD_COUNT);
            uiBlip = true;
            return MenuAction::NONE;
        }
        if (kp->code == sf::Keyboard::Key::Tab) {
            inControls = true; ctlSel = 0; ctlCapturing = false; ctlMsg = ""; uiBlip = true;
            return MenuAction::NONE;
        }
        if (kp->code == sf::Keyboard::Key::Enter && !playerName.empty()) {   // pick a mode first
            inModeSelect = true;
            ui::singlePhase = selectedMode >= 0;
            if (selectedMode >= 0) ui::singlePhaseIdx = selectedMode;
            ui::modeRow = 0; ui::phasePicker = false;
            modeSel = 0;
            boardView = selectedMode + 1;       // show the matching leaderboard
            uiBlip = true;
            return MenuAction::NONE;
        }
        if (kp->code == sf::Keyboard::Key::Backspace && !playerName.empty())
            playerName.pop_back();
        if (kp->code == sf::Keyboard::Key::Escape)
            return MenuAction::QUIT;
    }
    if (const auto* te = ev.getIf<sf::Event::TextEntered>()) {
        char32_t u = te->unicode;
        if (u >= 'a' && u <= 'z') u -= 32;                 // caps only
        if (u > 32 && u < 127 && playerName.size() < 14)   // > 32 = no spaces
            playerName += static_cast<char>(u);
    }
    return MenuAction::NONE;
}

// ── Update ────────────────────────────────────────────────────────────────────

void Menu::update(float dt) {
    ui::menuTyping = !inModeSelect || (!ui::phasePicker && ui::modeRow == 2 && ui::seedMode == 1);   // plain letters mute only where no text box is active
    blinkTimer += dt;
    borderAnim += dt;
    cursorBlink += dt;
    if (ctlMsgTimer > 0.f) ctlMsgTimer -= dt;
}

// ── Draw ──────────────────────────────────────────────────────────────────────

void Menu::drawControls(sf::RenderWindow& win, const sf::View& view) {
    win.setView(view);

    sf::RectangleShape bg(sf::Vector2f((float)LW, (float)LH));
    bg.setFillColor(BG);
    win.draw(bg);

    sf::Color bc = cycleColor();
    float pulse = std::sin(borderAnim * 2.1f) * 0.3f + 0.7f;
    sf::RectangleShape border(sf::Vector2f((float)LW - 4.f, (float)LH - 4.f));
    border.setPosition(sf::Vector2f(2.f, 2.f));
    border.setFillColor(sf::Color::Transparent);
    border.setOutlineColor(sf::Color(bc.r, bc.g, bc.b, static_cast<uint8_t>(160.f * pulse)));
    border.setOutlineThickness(3.f);
    win.draw(border);

    if (fontLoaded) {
        sf::Text title(font, "CONTROLS", 30 * 4);
        title.setScale({ 0.25f, 0.25f });
        sf::FloatRect tb = title.getLocalBounds();
        title.setOrigin({ tb.position.x + tb.size.x * 0.5f, tb.position.y + tb.size.y * 0.5f });
        title.setPosition(sf::Vector2f((float)LW * 0.5f, 34.f));
        title.setFillColor(TEXT_MAIN);
        win.draw(title);
    }
    sf::RectangleShape rule(sf::Vector2f((float)LW - 40.f, 1.f));
    rule.setPosition(sf::Vector2f(20.f, 62.f));
    rule.setFillColor(sf::Color(bc.r, bc.g, bc.b, 60));
    win.draw(rule);

    const float TOP = 70.f, ROW_H = 22.f;
    bool blinkOn = static_cast<int>(cursorBlink * 3.f) % 2 == 0;
    for (int i = 0; i < ACT_COUNT; ++i) {
        float y = TOP + i * ROW_H;
        bool sel = (i == ctlSel);

        if (sel) {
            sf::RectangleShape hi(sf::Vector2f((float)LW - 80.f, ROW_H - 2.f));
            hi.setPosition(sf::Vector2f(40.f, y));
            hi.setFillColor(sf::Color(bc.r, bc.g, bc.b, 28));
            hi.setOutlineColor(sf::Color(bc.r, bc.g, bc.b, 120));
            hi.setOutlineThickness(1.f);
            win.draw(hi);
        }
        drawText(win, keys::actionName(i), sf::Vector2f(56.f, y + 4.f), 11, sel ? TEXT_MAIN : TEXT_DIM);

        sf::Vector2f boxPos((float)LW - 56.f - 120.f, y + 2.f);
        sf::RectangleShape kb(sf::Vector2f(120.f, ROW_H - 6.f));
        kb.setPosition(boxPos);
        kb.setFillColor(pal::c(20, 20, 35));
        kb.setOutlineColor(sel ? sf::Color(bc.r, bc.g, bc.b, 200) : pal::c(70, 70, 90));
        kb.setOutlineThickness(1.f);
        win.draw(kb);

        std::string label = (sel && ctlCapturing)
            ? (blinkOn ? std::string("PRESS A KEY") : std::string())
            : keys::keyName(keys::bind()[i]);
        if (fontLoaded && !label.empty()) {
            sf::Text t(font, label, 10 * 4);
            t.setScale({ 0.25f, 0.25f });
            sf::FloatRect b = t.getLocalBounds();
            t.setOrigin({ b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f });
            t.setPosition(boxPos + kb.getSize() * 0.5f);
            t.setFillColor((sel && ctlCapturing) ? GOLD : (sel ? TEXT_MAIN : TEXT_DIM));
            win.draw(t);
        }
    }

    sf::RectangleShape rule2(sf::Vector2f((float)LW - 40.f, 1.f));
    rule2.setPosition(sf::Vector2f(20.f, 336.f));
    rule2.setFillColor(sf::Color(bc.r, bc.g, bc.b, 60));
    win.draw(rule2);

    drawText(win, "UP/DOWN - select     ENTER - rebind     BACKSPACE - default     R - reset all",
        sf::Vector2f(40.f, 344.f), 8, TEXT_DIM);
    drawText(win, "ESC or TAB - back", sf::Vector2f(40.f, 358.f), 8, TEXT_DIM);
    if (ctlMsgTimer > 0.f)
        drawText(win, ctlMsg, sf::Vector2f(40.f, 374.f), 9, GOLD);
    else
        drawText(win, "number keys 1-6, ENTER, ESC and TAB are reserved",
            sf::Vector2f(40.f, 374.f), 8, pal::c(70, 70, 90));
}

// The active abilities are the ones you pick at the start of a run (used with the active key).
static bool isActiveId(int id) { return UPGRADE_DEFS[id].active; }

// ── The game's name: big, loud and never still ───────────────────────────────────
// Layers: a ring of glow in the accent colour, a cyan / pink RGB split that tears apart in short
// glitch bursts every few seconds, and a white core that breathes. Small pixels drift up around it.
static void drawBigTitle(sf::RenderWindow& win, const sf::Font& font, float t, sf::Color accent) {
    const float cx = static_cast<float>(LW) * 0.5f, cy = 40.f;
    const unsigned PX = 58 * 4;
    // measure once so the title always fits the screen
    sf::Text probe(font, "LAST PIXEL", PX);
    const sf::FloatRect pb = probe.getLocalBounds();
    const float fit = std::min(1.f, (static_cast<float>(LW) - 70.f) / (pb.size.x * 0.25f));
    const float sc = 0.25f * fit;
    auto layer = [&](sf::Color col, float ox, float oy, float extra) {
        sf::Text s(font, "LAST PIXEL", PX);
        s.setScale({ sc * (1.f + extra), sc * (1.f + extra) });
        const sf::FloatRect b = s.getLocalBounds();
        s.setOrigin({ b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f });
        s.setPosition(sf::Vector2f(cx + ox, cy + oy));
        s.setFillColor(col);
        win.draw(s);
        };
    const float ph = std::fmod(t, 2.8f);
    const bool glitch = ph < 0.16f;                                   // a short burst every 2.8 s
    const float split = 2.6f + std::sin(t * 3.f) * 0.9f + (glitch ? 7.f : 0.f);
    const float jitter = glitch ? static_cast<float>((static_cast<int>(t * 60.f) % 3) - 1) * 2.5f : 0.f;
    const float breathe = 0.f;   // the title no longer swells in and out (the glow, RGB split and glitch stay)
    for (int k = 0; k < 8; ++k) {                                     // glow ring
        const float a = k * 0.7853982f;
        layer(sf::Color(accent.r, accent.g, accent.b, 46), std::cos(a) * 4.f, std::sin(a) * 4.f, breathe);
    }
    layer(pal::CYAN(190), -split + jitter, 0.f, breathe);             // RGB split
    layer(pal::PINK(190), split + jitter, 0.f, breathe);
    layer(pal::WHITE(), jitter * 0.5f, glitch ? 1.f : 0.f, breathe);   // core
    if (glitch) layer(pal::WHITE(90), -jitter * 3.f, -2.f, 0.f);       // torn slice
    for (int i = 0; i < 16; ++i) {                                    // drifting pixels
        const float fx = std::sin(i * 12.9898f) * 0.5f + 0.5f, fy = std::sin(i * 78.233f) * 0.5f + 0.5f;
        const float rise = std::fmod(t * (6.f + fy * 8.f) + i * 9.f, 34.f);
        const float alpha = (0.5f + 0.5f * std::sin(t * 2.f + i)) * (1.f - rise / 34.f);
        sf::RectangleShape p(sf::Vector2f(i % 3 == 0 ? 3.f : 2.f, i % 3 == 0 ? 3.f : 2.f));
        p.setPosition(sf::Vector2f(cx - 250.f + fx * 500.f, cy + 22.f - rise));
        const sf::Color pc = (i % 3 == 0) ? pal::PINK() : (i % 3 == 1 ? pal::CYAN() : accent);
        p.setFillColor(sf::Color(pc.r, pc.g, pc.b, static_cast<uint8_t>(220.f * alpha)));
        win.draw(p);
    }
}

void Menu::draw(sf::RenderWindow& win, const sf::View& view) {
    if (inControls) { drawControls(win, view); return; }
    if (inModeSelect) { drawModeSelect(win, view); return; }
    win.setView(view);

    // ── Background (translucent: the attract-mode game shows through) ──────────
    sf::RectangleShape bg(sf::Vector2f((float)LW, (float)LH));
    bg.setFillColor(sf::Color(BG.r, BG.g, BG.b, static_cast<uint8_t>(ui::menuBackdropAlpha)));
    win.draw(bg);

    // Subtle dot-grid
    for (int gx = 24; gx < LW; gx += 24)
        for (int gy = 24; gy < LH; gy += 24) {
            sf::RectangleShape dot(sf::Vector2f(1.f, 1.f));
            dot.setPosition(sf::Vector2f((float)gx, (float)gy));
            dot.setFillColor(pal::c(255, 255, 255, 14));
            win.draw(dot);
        }

    // ── Animated outer border (cycling phase colour) ──────────────────────────
    sf::Color bc = cycleColor();
    float pulse = std::sin(borderAnim * 2.1f) * 0.3f + 0.7f;

    // Outer ring
    sf::RectangleShape outerBorder(sf::Vector2f((float)LW - 4.f, (float)LH - 4.f));
    outerBorder.setPosition(sf::Vector2f(2.f, 2.f));
    outerBorder.setFillColor(sf::Color::Transparent);
    outerBorder.setOutlineColor(sf::Color(bc.r, bc.g, bc.b,
        static_cast<uint8_t>(160.f * pulse)));
    outerBorder.setOutlineThickness(3.f);
    win.draw(outerBorder);

    // Inner ring (slightly smaller, offset phase)
    float pulse2 = std::sin(borderAnim * 2.1f + 1.2f) * 0.25f + 0.45f;
    sf::RectangleShape innerBorder(sf::Vector2f((float)LW - 16.f, (float)LH - 16.f));
    innerBorder.setPosition(sf::Vector2f(8.f, 8.f));
    innerBorder.setFillColor(sf::Color::Transparent);
    innerBorder.setOutlineColor(sf::Color(bc.r, bc.g, bc.b,
        static_cast<uint8_t>(70.f * pulse2)));
    innerBorder.setOutlineThickness(1.f);
    win.draw(innerBorder);

    // ── Title ─────────────────────────────────────────────────────────────────
    if (fontLoaded) drawBigTitle(win, font, borderAnim, bc);

    // Horizontal rule under title
    sf::RectangleShape rule(sf::Vector2f((float)LW - 40.f, 1.f));
    rule.setPosition(sf::Vector2f(20.f, 78.f));
    rule.setFillColor(sf::Color(bc.r, bc.g, bc.b, 60));
    win.draw(rule);

    // ── Left panel  (name input + instructions) ───────────────────────────────
    const float LP = 22.f;   // left panel x start
    const float RP = 315.f;  // right panel x start
    const float PY = 86.f;   // top of both panels

    drawPanel(win, sf::Vector2f(LP, PY),
        sf::Vector2f(262.f, 255.f), pal::c(180, 180, 255));

    // Name section
    drawText(win, "PLAYER NAME", sf::Vector2f(LP + 8.f, PY + 6.f), 10, TEXT_DIM);

    // Input box
    float boxY = PY + 22.f;
    sf::RectangleShape inputBg(sf::Vector2f(246.f, 22.f));
    inputBg.setPosition(sf::Vector2f(LP + 8.f, boxY));
    inputBg.setFillColor(pal::c(20, 20, 35));
    inputBg.setOutlineColor(sf::Color(bc.r, bc.g, bc.b, 180));
    inputBg.setOutlineThickness(1.5f);
    win.draw(inputBg);

    // Name text + blinking cursor
    std::string displayed = playerName;
    bool cursorOn = static_cast<int>(cursorBlink * 2.f) % 2 == 0;
    if (cursorOn) displayed += '_';

    if (fontLoaded) {
        sf::Text nameText(font, displayed, 13 * 4);
        nameText.setScale({ 0.25f, 0.25f });
        nameText.setFillColor(playerName.empty() ? TEXT_DIM : TEXT_MAIN);
        nameText.setPosition(sf::Vector2f(LP + 12.f, boxY + 4.f));
        win.draw(nameText);
        if (playerName.empty() && !cursorOn) {
            sf::Text hint(font, "type your name...", 11 * 4);
            hint.setScale({ 0.25f, 0.25f });
            hint.setFillColor(pal::c(80, 80, 100));
            hint.setPosition(sf::Vector2f(LP + 12.f, boxY + 5.f));
            win.draw(hint);
        }
    }

    // Phases legend
    float iy = boxY + 34.f;
    drawText(win, "PHASES", sf::Vector2f(LP + 8.f, iy), 10, sf::Color(bc.r, bc.g, bc.b, 200));
    for (int k = 0; k < 10; ++k) {
        const int i = PHASE_ORDER[k];   // phase shown in slot k (colour order)
        float colX = LP + 12.f + static_cast<float>(k / 5) * 126.f;   // two columns of five
        float row = iy + 14.f + static_cast<float>(k % 5) * 24.f;
        // Coloured pip
        sf::RectangleShape pip(sf::Vector2f(8.f, 8.f));
        pip.setPosition(sf::Vector2f(colX, row + 1.f));
        pip.setFillColor(PHASE_COL[i]);
        win.draw(pip);
        drawText(win, PHASE_NAME[i], sf::Vector2f(colX + 12.f, row), 9, PHASE_COL[i]);
        drawText(win, PHASE_DESC[i], sf::Vector2f(colX + 12.f, row + 11.f), 8, TEXT_DIM);
    }

    // ── Right panel (high scores: one board per mode, with abilities + phase) ──
    drawPanel(win, sf::Vector2f(RP, PY),
        sf::Vector2f(262.f, 255.f), GOLD);

    {
        std::string boardName = (boardView == 0) ? "ALL PHASES" : PHASE_NAME[boardView - 1];
        drawText(win, "< " + boardName + " >", sf::Vector2f(RP + 8.f, PY + 6.f), 10,
            (boardView == 0) ? GOLD : PHASE_COL[boardView - 1]);
    }

    // Thin separator
    sf::RectangleShape sep(sf::Vector2f(246.f, 1.f));
    sep.setPosition(sf::Vector2f(RP + 8.f, PY + 20.f));
    sep.setFillColor(pal::c(255, 210, 60, 50));
    win.draw(sep);

    const auto& top = scores.getTop(boardView);
    if (top.empty()) {
        drawText(win, "no scores yet",
            sf::Vector2f(RP + 60.f, PY + 50.f), 10, TEXT_DIM);
    }
    else {
        for (int i = 0; i < (int)top.size() && i < 8; ++i) {
            float ry = PY + 26.f + i * 28.f;
            sf::Color rowCol = (i == 0) ? GOLD
                : (i == 1) ? pal::c(200, 200, 200)
                : (i == 2) ? pal::c(205, 120, 60)
                : TEXT_DIM;

            drawText(win, std::to_string(i + 1) + ".", sf::Vector2f(RP + 8.f, ry), 10, rowCol);

            std::string nm = top[i].name;
            if (nm.size() > 12) nm = nm.substr(0, 11) + "...";
            drawText(win, nm, sf::Vector2f(RP + 30.f, ry), 10, rowCol);

            // Score (right-aligned)
            if (fontLoaded) {
                sf::Text scoreText(font, std::to_string(top[i].score), 16 * 4);   // big, easy to read
                scoreText.setScale({ 0.25f, 0.25f });
                sf::FloatRect stb = scoreText.getLocalBounds();
                scoreText.setPosition(sf::Vector2f(
                    RP + 258.f - (stb.size.x + stb.position.x) * 0.25f, ry - 3.f));
                scoreText.setFillColor(rowCol);
                win.draw(scoreText);
            }

            // Second line: the phase the run ended in, then the abilities they had
            float ly = ry + 12.f;
            float ix = RP + 8.f;
            std::string u = top[i].upgrades;
            if (u == "CLASSIC") drawText(win, "CLASSIC", sf::Vector2f(ix, ly), 8, pal::CYAN());   // classic runs have no upgrades
            // Two passes over the saved list: the active ability first, then a thin divider, then the passives
            for (int pass = 0; pass < 2; ++pass) {
                const bool wantActive = (pass == 0);
                size_t pos = 0;
                int shown = 0;
                bool drewAny = false;
                while (pos < u.size() && shown < 18) {
                    size_t comma = u.find(',', pos);
                    std::string tok = u.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos);
                    pos = (comma == std::string::npos) ? u.size() : comma + 1;
                    size_t colon = tok.find(':');
                    if (colon == std::string::npos) continue;
                    int id = std::atoi(tok.substr(0, colon).c_str());
                    if (id < 0 || id >= UPGRADE_COUNT) continue;
                    if (isActiveId(id) != wantActive) continue;
                    drawIcon(win, static_cast<UpgradeID>(id), sf::Vector2f(ix, ly), 8.f, iconColor(static_cast<UpgradeID>(id)));
                    int lvlShown = std::clamp(std::atoi(tok.substr(colon + 1).c_str()), 1, 3);   // level pips under the icon
                    if (UPGRADE_DEFS[id].cap <= 1) lvlShown = 0;   // 1/1 upgrades get no dots at all
                    for (int d = 0; d < lvlShown; ++d) {
                        sf::RectangleShape dot(sf::Vector2f(2.f, 2.f));
                        dot.setPosition(sf::Vector2f(ix + 1.f + d * 3.f, ly + 10.f));
                        dot.setFillColor(pal::c(255, 210, 60));
                        win.draw(dot);
                    }
                    ix += 10.f;
                    ++shown;
                    drewAny = true;
                }
                if (wantActive && drewAny) {   // divider between the active ability and the passives
                    sf::RectangleShape div(sf::Vector2f(1.f, 11.f));
                    div.setPosition(sf::Vector2f(ix + 1.f, ly - 1.f));
                    div.setFillColor(pal::c(255, 255, 255, 70));
                    win.draw(div);
                    ix += 6.f;
                }
            }

            if (i < (int)top.size() - 1 && i < 7) {
                sf::RectangleShape rowSep(sf::Vector2f(246.f, 1.f));
                rowSep.setPosition(sf::Vector2f(RP + 8.f, ry + 27.f));
                rowSep.setFillColor(pal::c(255, 210, 60, 15));
                win.draw(rowSep);
            }
        }
    }

    if (fontLoaded)   // mute hint, top right (CTRL+M here, because letter keys type your name)
        ui::text(win, font, ui::muted ? "MUTED  (CTRL+" + keys::keyName(keys::get(Act::MUTE)) + ")" : "CTRL+" + keys::keyName(keys::get(Act::MUTE)) + " - mute", static_cast<float>(LW) - 12.f, 8.f, 8.f, ui::muted ? GOLD : TEXT_DIM, 2);

    // ── Bottom rule + start prompt ────────────────────────────────────────────
    sf::RectangleShape rule2(sf::Vector2f((float)LW - 40.f, 1.f));
    rule2.setPosition(sf::Vector2f(20.f, 349.f));
    rule2.setFillColor(sf::Color(bc.r, bc.g, bc.b, 60));
    win.draw(rule2);

    bool blinkOn = static_cast<int>(blinkTimer * 2.2f) % 2 == 0;

    if (playerName.empty()) {
        // Prompt to enter name first
        drawText(win, "enter your name to start",
            sf::Vector2f(170.f, 358.f), 10, TEXT_DIM);
    }
    else if (blinkOn) {
        // Blink the start prompt
        std::string startStr = "PRESS ENTER - CHOOSE MODE";
        if (fontLoaded) {
            sf::Text st(font, startStr, 13 * 4);
            st.setScale({ 0.25f, 0.25f });
            sf::FloatRect stb = st.getLocalBounds();
            st.setOrigin({ stb.position.x + stb.size.x * 0.5f,
                           stb.position.y + stb.size.y * 0.5f });
            st.setPosition(sf::Vector2f((float)LW * 0.5f, 365.f));
            st.setFillColor(sf::Color(bc.r, bc.g, bc.b, 230));
            win.draw(st);
        }
    }

    drawText(win, "ESC - quit during play", sf::Vector2f(LP, 384.f), 8, TEXT_DIM);
    drawText(win, "TAB - controls", sf::Vector2f(RP + 160.f, 384.f), 8, TEXT_DIM);
    drawText(win, "LEFT/RIGHT - boards", sf::Vector2f(RP + 20.f, 384.f), 8, TEXT_DIM);
}