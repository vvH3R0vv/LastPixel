#pragma once
// ── Everything the game needs lives INSIDE the exe ───────────────────────────────────────
// The font and the music are Windows resources (see LastPixel.rc), so there are no files to ship.
// Settings and high scores are saved in the user's AppData folder (or next to the exe in portable mode).
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <string>
#include <vector>
#include <cstdint>

namespace assets {

	inline constexpr const char* RES_FONT = "NASA_FONT";     // names used in LastPixel.rc
	inline constexpr const char* RES_MUSIC = "GAME_MUSIC";

	// Opens the embedded resource; if the exe has none (a build without the .rc) it falls back to the
	// file next to the exe, then to the current folder.
	bool openFont(sf::Font& font, const char* resourceName, const std::string& fileName);
	bool openMusic(sf::Music& music, const char* resourceName, const std::string& fileName);

	// Makes settings (keybinds.txt) and scores save to %APPDATA%\LastPixel so the game also works from a
	// read-only folder or a zip. Put an empty file called portable.txt next to the exe to keep them beside it.
	void useUserDataFolder();

	// The LP mark as RGBA pixels (size x size) for sf::Window::setIcon. It is drawn from the same geometry as
	// LastPixel.ico, so the exe icon, the taskbar and the window all match.
	std::vector<std::uint8_t> windowIconPixels(unsigned size);

} // namespace assets