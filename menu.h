#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "scores.h"

enum class MenuAction { NONE, START, QUIT };

class Menu {
public:
    std::string  playerName;
    ScoreManager scores;
    int          selectedMode = -1;   // -1 = all phases (random), 0..9 = a single phase
    int          boardView = 0;       // leaderboard being shown (0 = all phases, 1..10 = one per phase)
    bool         uiBlip = false;   // set when a UI sound should play (abovetale.cpp reads/clears it)

    Menu();
    bool loadFont(const std::string& path);

    // Feed every polled sf::Event here while the menu is active.
    // Returns START when the player presses Enter with a non-empty name.
    MenuAction handleEvent(const sf::Event& ev);

    // Advance animations (call once per frame with the frame delta-time).
    void update(float dt);

    // Render the full menu over a cleared window.
    void draw(sf::RenderWindow& win, const sf::View& view);

private:
    sf::Font font;
    bool     fontLoaded = false;

    float blinkTimer = 0.f;   // drives the "Press Enter" blink
    float borderAnim = 0.f;   // drives the cycling phase-color border
    float cursorBlink = 0.f;   // drives the text-input cursor blink

    // Controls (key rebinding) screen, opened with TAB
    bool        inControls = false;
    bool        ctlCapturing = false;
    int         ctlSel = 0;
    std::string ctlMsg;
    float       ctlMsgTimer = 0.f;
    void handleControls(const sf::Event& ev);

    // Mode select screen (shown after Enter): all phases, or one phase only
    bool        inModeSelect = false;
    int         modeSel = 0;
    MenuAction  handleModeSelect(const sf::Event& ev);
    void        drawModeSelect(sf::RenderWindow& win, const sf::View& view);
    void drawControls(sf::RenderWindow& win, const sf::View& view);

    // Helpers
    void drawPanel(sf::RenderWindow& win, sf::Vector2f pos, sf::Vector2f sz, sf::Color col) const;
    void drawText(sf::RenderWindow& win, const std::string& str, sf::Vector2f pos,
        unsigned int size, sf::Color col) const;
    sf::Color cycleColor() const;   // smooth phase-color cycle for the outer border
};