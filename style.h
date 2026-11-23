#pragma once
// ── One shared look for the whole game ───────────────────────────────────────
//  pal::  the colour palette (18 colours). pal::c() snaps any colour to it.
//  ui::   the one text style: fixed size steps + 1px drop shadow.
#include <SFML/Graphics.hpp>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <ctime>

namespace pal {

    struct Entry { std::uint8_t r, g, b; };

    inline constexpr Entry TABLE[] = {
        {   0,   0,   0 },   // BLACK
        {  22,  20,  40 },   // INK      (panel backgrounds)
        {  70,  70, 100 },   // SLATE    (dim UI)
        { 140, 140, 165 },   // GREY
        { 215, 215, 230 },   // PALE
        { 255, 255, 255 },   // WHITE
        { 255,  64,  72 },   // RED
        { 128,  28,  44 },   // MAROON
        { 255, 150,  40 },   // ORANGE
        { 255, 224,  64 },   // YELLOW
        {  72, 230, 104 },   // GREEN
        {  24, 128,  64 },   // DKGREEN
        {  72, 220, 255 },   // CYAN
        {  48, 104, 240 },   // BLUE
        {  28,  48, 150 },   // DKBLUE
        { 164,  88, 255 },   // PURPLE
        { 255,  88, 204 },   // PINK
        { 120,  70,  30 },   // BROWN
    };
    inline constexpr int COUNT = static_cast<int>(sizeof(TABLE) / sizeof(TABLE[0]));

    // nearest palette colour (perceptually weighted RGB distance); alpha is kept as given
    inline sf::Color snap(int r, int g, int b, int a = 255) {
        int best = 0;
        long long bestD = 0x7fffffffffffffffLL;   // (long is only 32 bits on Windows)
        for (int i = 0; i < COUNT; ++i) {
            const long long rm = (r + TABLE[i].r) / 2;
            const long long dr = r - TABLE[i].r, dg = g - TABLE[i].g, db = b - TABLE[i].b;
            const long long d = (((512 + rm) * dr * dr) >> 8) + 4 * dg * dg + (((767 - rm) * db * db) >> 8);
            if (d < bestD) { bestD = d; best = i; }
        }
        return sf::Color(TABLE[best].r, TABLE[best].g, TABLE[best].b, static_cast<std::uint8_t>(a));
    }
    inline sf::Color c(int r, int g, int b, int a = 255) { return snap(r, g, b, a); }
    inline sf::Color c(sf::Color col) { return snap(col.r, col.g, col.b, col.a); }

    inline sf::Color entry(int i, int a = 255) {
        return sf::Color(TABLE[i].r, TABLE[i].g, TABLE[i].b, static_cast<std::uint8_t>(a));
    }
    // named access (alpha optional)
    inline sf::Color BLACK(int a = 255) { return entry(0, a); }
    inline sf::Color INK(int a = 255) { return entry(1, a); }
    inline sf::Color SLATE(int a = 255) { return entry(2, a); }
    inline sf::Color GREY(int a = 255) { return entry(3, a); }
    inline sf::Color PALE(int a = 255) { return entry(4, a); }
    inline sf::Color WHITE(int a = 255) { return entry(5, a); }
    inline sf::Color RED(int a = 255) { return entry(6, a); }
    inline sf::Color MAROON(int a = 255) { return entry(7, a); }
    inline sf::Color ORANGE(int a = 255) { return entry(8, a); }
    inline sf::Color YELLOW(int a = 255) { return entry(9, a); }
    inline sf::Color GREEN(int a = 255) { return entry(10, a); }
    inline sf::Color DKGREEN(int a = 255) { return entry(11, a); }
    inline sf::Color CYAN(int a = 255) { return entry(12, a); }
    inline sf::Color BLUE(int a = 255) { return entry(13, a); }
    inline sf::Color DKBLUE(int a = 255) { return entry(14, a); }
    inline sf::Color PURPLE(int a = 255) { return entry(15, a); }
    inline sf::Color PINK(int a = 255) { return entry(16, a); }
    inline sf::Color BROWN(int a = 255) { return entry(17, a); }

} // namespace pal

namespace ui {

    // Every text in the game uses one of these pixel heights. Requested sizes snap DOWN to the
    // nearest step, so layouts never overflow.
    inline constexpr float SIZES[] = { 7.f, 8.f, 10.f, 12.f, 16.f, 22.f, 34.f };
    inline float snapSize(float px) {
        float best = SIZES[0];
        for (float s : SIZES) if (s <= px + 0.01f) best = s;
        return best;
    }

    // global fade multiplier for text (used by the results screen fade-in)
    inline float alpha = 1.f;

    // align: 0 = left, 1 = centre, 2 = right.   y is the TOP of the text.
    inline void text(sf::RenderTarget& win, const sf::Font& font, const std::string& str,
        float x, float y, float px, sf::Color col, int align = 0, bool shadow = true)
    {
        const float size = snapSize(px);
        sf::Text t(font, str, static_cast<unsigned int>(size * 4.f));
        t.setScale({ 0.25f, 0.25f });
        const sf::FloatRect b = t.getLocalBounds();
        const float w = (b.position.x + b.size.x) * 0.25f;
        if (align == 1) x -= w * 0.5f;
        else if (align == 2) x -= w;
        col.a = static_cast<std::uint8_t>(col.a * alpha);
        if (shadow && col.a > 0) {
            t.setPosition(sf::Vector2f(x + 1.f, y + 1.f));
            t.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(col.a * 0.7f)));
            win.draw(t);
        }
        t.setPosition(sf::Vector2f(x, y));
        t.setFillColor(col);
        win.draw(t);
    }

    // like text(), but with a free size and a scale (used for pop / zoom effects)
    inline void textScaled(sf::RenderTarget& win, const sf::Font& font, const std::string& str,
        float x, float y, float px, float scale, sf::Color col, int align = 0, bool shadow = true)
    {
        sf::Text t(font, str, static_cast<unsigned int>(px * 4.f));
        const float sc = 0.25f * scale;
        t.setScale({ sc, sc });
        const sf::FloatRect b = t.getLocalBounds();
        const float w = (b.position.x + b.size.x) * sc;
        if (align == 1) x -= w * 0.5f;
        else if (align == 2) x -= w;
        col.a = static_cast<std::uint8_t>(col.a * alpha);
        if (shadow && col.a > 0) {
            t.setPosition(sf::Vector2f(x + 1.f, y + 1.f));
            t.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(col.a * 0.7f)));
            win.draw(t);
        }
        t.setPosition(sf::Vector2f(x, y));
        t.setFillColor(col);
        win.draw(t);
    }

    // ── shared run settings (set in the menu, read by the main loop) ──────────────
    inline int menuBackdropAlpha = 255;   // < 255: the attract-mode game shows through behind the menu
    inline bool muted = false;           // mirrors Game::isMuted (read by the menu to show MUTED)
    inline bool menuTyping = true;        // true while plain letter keys type text (name / seed): mute then needs CTRL+M
    inline int seedMode = 0;              // 0 = random seed every run, 1 = a seed you type
    inline std::string customSeed;        // the typed seed (up to 6 hex digits), used when seedMode == 1

    // the new-run screen
    inline bool classic = false;          // no abilities at all; orbs heal
    inline bool pacifist = false;         // no health, a hit counter instead
    inline bool singlePhase = false;      // false = cycle through every phase
    inline int  singlePhaseIdx = 2;       // which phase (index) when singlePhase
    inline bool phasePicker = false;      // the phase list is open
    inline int  modeRow = 0;              // selected row of the new-run screen

    // "A3F9C1" -> 0xA3F9C1  (the same 6-digit code the results screen shows)
    inline std::uint32_t parseSeed(const std::string& hex) {
        return static_cast<std::uint32_t>(std::strtoul(hex.c_str(), nullptr, 16)) & 0xFFFFFFu;
    }
    inline std::uint32_t randomSeed() {
        static std::uint32_t k = 0;
        return (static_cast<std::uint32_t>(std::time(nullptr)) * 2654435761u + (++k) * 40503u + static_cast<std::uint32_t>(std::rand())) & 0xFFFFFFu;
    }

    // the seed for the next run, according to the setting in the mode-select screen
    inline std::uint32_t chosenSeed() {
        if (seedMode == 1 && !customSeed.empty()) return parseSeed(customSeed);
        return randomSeed();
    }

} // namespace ui