#include <SFML/Graphics.hpp>
#include <optional>
#include <cstdlib>
#include <algorithm>
#include <cstdint>
#include <vector>
#include <string>
#include <ctime>

#include "constants.h"
#include "view.h"
#include "game.h"
#include "menu.h"
#include "keybinds.h"
#include "style.h"
#include "assets.h"

#ifdef _WIN32
#  define NOMINMAX
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#  pragma comment(lib, "user32.lib")   // ShowWindow / GetConsoleWindow
#endif

// ── Application state ─────────────────────────────────────────────────────────
enum class AppState { MENU, PLAYING };

int main() {
#ifdef _WIN32
    {   // Hide the console first (FreeConsole alone can leave the window open), then detach from it
        HWND con = GetConsoleWindow();
        if (con) ShowWindow(con, SW_HIDE);
        FreeConsole();
    }
#endif
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    assets::useUserDataFolder();   // settings and scores save to %APPDATA%\\LastPixel
    keys::load();   // saved key bindings (keybinds.txt)

    sf::VideoMode    desktop = sf::VideoMode::getDesktopMode();
    sf::RenderWindow window(desktop, "Last Pixel", sf::State::Fullscreen);
    window.setFramerateLimit(60);

    // Window / taskbar icon: pink square cracked by a thin dark diagonal, halves nudged apart
    {
        const unsigned N = 32;
        const float m = 0.12f, sh = 0.03f;
        std::vector<std::uint8_t> px(N * N * 4);
        for (unsigned y = 0; y < N; ++y)
            for (unsigned x = 0; x < N; ++x) {
                float u = (x + 0.5f) / N, v = (y + 0.5f) / N;
                bool a = (u + sh >= m) && (v + sh >= m) && (u + v <= 1.f - 2.f * sh);
                bool b = (u - sh <= 1.f - m) && (v - sh <= 1.f - m) && (u + v >= 1.f + 2.f * sh);
                std::uint8_t* p = &px[(y * N + x) * 4];
                if (a || b) { p[0] = 255; p[1] = 80; p[2] = 200; }
                else { p[0] = 0;   p[1] = 0;  p[2] = 0; }
                p[3] = 255;
            }
        window.setIcon(sf::Vector2u(N, N), px.data());
    }

    sf::View gameView = makeGameView(window);

    Menu      menu;
    Game      game;
    AppState  state = AppState::MENU;

    // Both objects share the same font file
    menu.loadFont("Nasa.ttf");
    game.startAttract();   // the game plays itself behind the menu

    // Leave a run for the menu (the demo starts again behind it)
    auto goToMenu = [&]() { state = AppState::MENU; game.startAttract(); };
    // Start a fresh run right away, without visiting the menu
    auto restartRun = [&](bool newSeed) {
        if (newSeed) game.seed = ui::randomSeed();
        game.attract = false;
        game.reset();
        state = AppState::PLAYING;
        playSfx(SND_START, 90.f);
        };

    sf::Clock clock;

    while (window.isOpen()) {
        while (const std::optional ev = window.pollEvent()) {

            // ── Global events ─────────────────────────────────────────────────
            if (ev->is<sf::Event::Closed>()) window.close();

            if (ev->is<sf::Event::Resized>())
                gameView = makeGameView(window);

            // ── Menu events ───────────────────────────────────────────────────
            if (state == AppState::MENU) {
                game.music.pause();
                // Mute in the menu: M (or CTRL+M while a letter key would type into the name / seed box)
                if (const auto* mk = ev->getIf<sf::Event::KeyPressed>())
                    if (mk->code == keys::get(Act::MUTE) && (!ui::menuTyping || mk->control)) {
                        game.isMuted = !game.isMuted;
                        continue;
                    }
                std::size_t nameLen = menu.playerName.size();
                MenuAction action = menu.handleEvent(*ev);
                if (menu.uiBlip) { playSfx(SND_UI, 60.f); menu.uiBlip = false; }
                if (menu.playerName.size() > nameLen)      playSfx(SND_TYPE, 70.f);
                else if (menu.playerName.size() < nameLen) playSfx(SND_BACKSPACE, 70.f);
                if (action == MenuAction::START) {
                    playSfx(SND_START, 90.f);
                    game.forcedPhase = menu.selectedMode;   // -1 = all phases, 0..9 = one phase only
                    game.attract = false;
                    game.classic = ui::classic;      // no abilities at all
                    game.pacifist = ui::pacifist;    // no health, a hit counter instead
                    game.seed = ui::chosenSeed();   // random, daily, or the seed typed in the mode-select screen
                    game.reset();
                    state = AppState::PLAYING;   // music starts once the draft is done
                }
                if (action == MenuAction::QUIT) window.close();  // add this
            }

            // ── In-game events ────────────────────────────────────────────────
            else {
                if (const auto* kp = ev->getIf<sf::Event::KeyPressed>()) {
                    // ESC while playing → quit to menu immediately
                    if (kp->code == sf::Keyboard::Key::Escape) {
                        if (game.isUpgradeScreen) game.toggleUpgradeScreen();   // ESC closes the upgrade screen first
                        else                      goToMenu();
                    }
                    // P → toggle pause
                    if (kp->code == keys::get(Act::PAUSE) && !game.isDrafting && !game.isUpgradeScreen) {
                        game.isPaused = !game.isPaused;
                        playSfx(SND_PAUSE, 80.f);
                        if (game.isPaused) game.music.pause();
                        else               game.music.play();
                    }
                    // ENTER while paused → restart the run (same seed) without the menu
                    if (game.isPaused && kp->code == sf::Keyboard::Key::Enter) restartRun(false);
                    // M → toggle sound
                    if (kp->code == keys::get(Act::MUTE)) {
                        game.isMuted = !game.isMuted;
                        if (game.isMuted) game.music.setVolume(0);
                        else               game.music.setVolume(100);
                    }
                    // U -> open / close the full-screen upgrade menu
                    if (kp->code == keys::get(Act::UPGRADES)) game.toggleUpgradeScreen();
                    if (game.isUpgradeScreen) {
                        if (kp->code == sf::Keyboard::Key::Left)  game.upgradeScreenMove(-1, 0);
                        if (kp->code == sf::Keyboard::Key::Right) game.upgradeScreenMove(1, 0);
                        if (kp->code == sf::Keyboard::Key::Up)    game.upgradeScreenMove(0, -1);
                        if (kp->code == sf::Keyboard::Key::Down)  game.upgradeScreenMove(0, 1);
                        if (kp->code == sf::Keyboard::Key::Enter) game.upgradeScreenPick();
                    }
                    // Results screen (shown once the death sequence is over): ENTER = play a NEW seed,
                    // S = replay the same seed, SPACE = menu. The score is saved either way.
                    if (game.resultsReady() && (kp->code == sf::Keyboard::Key::Space ||
                        kp->code == sf::Keyboard::Key::Enter || kp->code == sf::Keyboard::Key::S)) {
                        int board = menu.selectedMode + 1;   // 0 = all phases, 1..10 = single-phase boards
                        menu.scores.addScore(menu.playerName, (int)game.score, board,
                            game.phaseIndex(), game.classic ? std::string("CLASSIC") : game.upgradeSummary());   // classic runs are tagged (they have no upgrades)
                        menu.boardView = board;
                        if (kp->code == sf::Keyboard::Key::Space) { playSfx(SND_UI, 80.f); goToMenu(); }
                        else restartRun(kp->code == sf::Keyboard::Key::Enter);   // ENTER: new seed, S: same seed
                    }
                    // 1-6 → pick a card in the pre-game draft
                    if (game.isDrafting) {
                        static const sf::Keyboard::Key draftKeys[8] = {
                            sf::Keyboard::Key::Num1, sf::Keyboard::Key::Num2, sf::Keyboard::Key::Num3,
                            sf::Keyboard::Key::Num4, sf::Keyboard::Key::Num5, sf::Keyboard::Key::Num6,
                            sf::Keyboard::Key::Num7, sf::Keyboard::Key::Num8 };
                        for (int i = 0; i < 8; ++i)
                            if (kp->code == draftKeys[i]) game.handleDraft(i + 1);
                    }
                    // (quick-pick keys 1-4 removed: upgrades are picked on the [U] upgrade screen)
                }

                // Mouse: draft cards, upgrade screen, upgrade badge
                if (const auto* mb = ev->getIf<sf::Event::MouseButtonPressed>()) {
                    if (game.isDrafting) {
                        sf::Vector2f m = window.mapPixelToCoords(mb->position, gameView);
                        auto draftRects = game.getDraftCardRects();
                        for (int i = 0; i < game.draftCardCount(); ++i) {
                            if (draftRects[i].contains(m)) { game.handleDraft(i + 1); break; }
                        }
                    }
                    if (game.isUpgradeScreen) {
                        sf::Vector2f m = window.mapPixelToCoords(mb->position, gameView);
                        game.upgradeScreenClick(m);
                    }
                    else if (!game.isPaused && !game.isDead && !game.isDrafting) {
                        // click the always-visible upgrade badge (top right) to open the upgrade screen
                        sf::Vector2f m = window.mapPixelToCoords(mb->position, gameView);
                        if (game.getChoiceCardRects()[4].contains(m)) game.toggleUpgradeScreen();
                    }
                }
            }
        }

        // ── Update ────────────────────────────────────────────────────────────
        float dt = clock.restart().asSeconds();
        ui::muted = game.isMuted;
        // The soft tune plays on the menu and, after a second of silence, on the death screen. It eases
        // in slowly and fades out as the next run starts (the moment you press ENTER to choose an ability).
        const bool tuneWanted = state == AppState::MENU ||
            (state == AppState::PLAYING && game.isDead && game.deathTime() >= 1.f);
        menuTune(tuneWanted, game.isMuted, dt);
        if (state == AppState::MENU) { menu.update(dt); game.update(dt); }   // the demo keeps playing behind the menu
        else                            game.update(dt);

        if (game.isDead) game.music.pause();

        // ── Draw ──────────────────────────────────────────────────────────────
        window.clear(sf::Color::Black);
        if (state == AppState::MENU) {
            ui::menuBackdropAlpha = 205;               // let the demo game show through the menu
            game.draw(window, gameView);
            menu.draw(window, gameView);
        }
        else                            game.draw(window, gameView);
        window.display();
    }

    return 0;
}