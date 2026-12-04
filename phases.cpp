// phases.cpp - phase colours, names, shades and phase changes
#include "game_internal.h"

// ── Phase helpers ─────────────────────────────────────────────────────────────

sf::Color Game::phaseColor() const { return PHASES[static_cast<int>(currentPhase)].color; }

const char* Game::phaseName() const { return PHASES[static_cast<int>(currentPhase)].name; }

// Every attack is drawn in a shade of the current phase colour.
sf::Color Game::phaseShade(sf::Color base) const {
    float y = (base.r * 0.299f + base.g * 0.587f + base.b * 0.114f) / 255.f;
    if (currentPhase == PhaseType::VOID) {
        float g = std::clamp(y * 255.f + gShadeJitter * 120.f, 20.f, 255.f);
        uint8_t v = static_cast<uint8_t>(g);
        return sf::Color(v, v, v);
    }
    if (currentPhase == PhaseType::ECHO) return pal::c(255, 150, 225);   // pink, but lighter than the player (255,80,200)

    sf::Color pc = phaseColor();
    // darker for dim attacks, paler for bright ones, plus a random shade per attack
    float f = 0.55f + 0.9f * y + gShadeJitter + (static_cast<float>(rand() % 100) / 100.f - 0.5f) * 0.16f;
    f = std::max(0.4f, f);
    if (f <= 1.f)
        return sf::Color(static_cast<uint8_t>(pc.r * f), static_cast<uint8_t>(pc.g * f), static_cast<uint8_t>(pc.b * f));
    float t = std::min(1.f, f - 1.f);      // toward white
    return sf::Color(static_cast<uint8_t>(pc.r + (255 - pc.r) * t),
        static_cast<uint8_t>(pc.g + (255 - pc.g) * t),
        static_cast<uint8_t>(pc.b + (255 - pc.b) * t));
}

void Game::pickNewPhase() {
    const PhaseType prevPhase = currentPhase;
    if (forcedPhase >= 0) {
        currentPhase = static_cast<PhaseType>(forcedPhase);   // named after a phase: only that one
    }
    else {
        int pick;
        do { pick = phaseRand(static_cast<int>(PHASES.size())); } while (static_cast<PhaseType>(pick) == currentPhase || !PHASES[pick].playable);
        currentPhase = static_cast<PhaseType>(pick);
    }
    sfx(SND_PHASE, 80.f);

    dotZones.clear();            // toxic zones never carry over
    gAdaptiveUsed = false;       // Adaptive: a new phase, a new first hit

    // ECHO: the arena is smaller for the entire phase
    if (currentPhase == PhaseType::ECHO) {
        box = SHRUNK_BOX; isShrunk = true; shrinkActive = 1e9f; shrinkTelegraph = 0.f;
        player.shape.setPosition(sf::Vector2f(
            std::clamp(player.shape.getPosition().x, box.position.x, box.position.x + box.size.x - player.shape.getSize().x),
            std::clamp(player.shape.getPosition().y, box.position.y, box.position.y + box.size.y - player.shape.getSize().y)));
        addShake(4.f, 0.3f);
    }
    else if (prevPhase == PhaseType::ECHO) {
        box = NORMAL_BOX; isShrunk = false; shrinkActive = 0.f;
    }

    phaseTimer = std::max(10.f, 20.f - difficultyFactor * 0.4f)
        + static_cast<float>(phaseRand(6));

    phaseNameTimer = 1.8f;
}