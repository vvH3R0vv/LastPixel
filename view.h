#pragma once
#include <SFML/Graphics.hpp>

// Returns a letterboxed sf::View that maps the LW×LH logical space into the
// window while preserving the aspect ratio.  Black bars fill the remainder.
// Call once on startup and again on every sf::Event::Resized.
sf::View makeGameView(const sf::RenderWindow& win);