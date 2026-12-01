#include "assets.h"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#ifdef _WIN32
#  define NOMINMAX
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#endif

namespace fs = std::filesystem;

namespace {

    struct Blob { const void* data = nullptr; std::size_t size = 0; };

    // A resource linked into the exe (empty when there is none or on a non-Windows build).
    Blob embedded(const char* name) {
#ifdef _WIN32
        HRSRC res = FindResourceA(nullptr, name, MAKEINTRESOURCEA(10));   // 10 = RT_RCDATA
        if (!res) return {};
        HGLOBAL h = LoadResource(nullptr, res);
        if (!h) return {};
        return { LockResource(h), static_cast<std::size_t>(SizeofResource(nullptr, res)) };
#else
        (void)name;
        return {};
#endif
    }

    fs::path exeDir() {
        static const fs::path dir = [] {
#ifdef _WIN32
            wchar_t buf[MAX_PATH];
            if (GetModuleFileNameW(nullptr, buf, MAX_PATH)) return fs::path(buf).parent_path();
#endif
            return fs::current_path();
            }();
        return dir;
    }

    // The folder the game was started from (in Visual Studio: the project folder). Remembered before the
    // working directory is switched to AppData, so the font and music files are still found there.
    fs::path startDir() {
        static const fs::path dir = fs::current_path();
        return dir;
    }

} // namespace

namespace assets {

    bool openFont(sf::Font& font, const char* resourceName, const std::string& fileName) {
        const Blob b = embedded(resourceName);
        if (b.data && font.openFromMemory(b.data, b.size)) return true;   // the resource stays mapped for the whole run
        for (const fs::path& dir : { exeDir(), startDir() }) {   // next to the exe, then where the game was started
            const fs::path p = dir / fileName;
            if (fs::exists(p) && font.openFromFile(p)) return true;
        }
        if (font.openFromFile(fileName)) return true;
#ifdef _WIN32
        MessageBoxA(nullptr, "The font could not be loaded, so no text will show.\n"
            "Rebuild with Nasa.ttf next to CMakeLists.txt (it is embedded in the exe), "
            "or place Nasa.ttf next to LastPixel.exe.", "Last Pixel", MB_OK | MB_ICONWARNING);
#endif
        return false;
    }

    bool openMusic(sf::Music& music, const char* resourceName, const std::string& fileName) {
        const Blob b = embedded(resourceName);
        if (b.data && music.openFromMemory(b.data, b.size)) return true;
        for (const fs::path& dir : { exeDir(), startDir() }) {
            const fs::path p = dir / fileName;
            if (fs::exists(p) && music.openFromFile(p)) return true;
        }
        return music.openFromFile(fileName);
    }

    void useUserDataFolder() {
        (void)startDir();   // remember the start folder before anything changes it
#ifdef _WIN32
        try {
            const fs::path exe = exeDir();
            if (fs::exists(exe / "portable.txt")) { fs::current_path(exe); return; }   // portable: everything beside the exe
            if (fs::exists(startDir() / "portable.txt")) return;                       // portable: stay in the start folder (handy while developing)
            wchar_t* appData = nullptr;
            std::size_t len = 0;
            if (_wdupenv_s(&appData, &len, L"APPDATA") != 0 || !appData) return;
            const fs::path dir = fs::path(appData) / "LastPixel";
            std::free(appData);
            fs::create_directories(dir);
            fs::current_path(dir);   // keybinds.txt and the score file are read / written relative to here
        }
        catch (...) {}               // if anything fails the game just keeps using the current folder
#endif
    }

    std::vector<std::uint8_t> windowIconPixels(unsigned size) {
        // Geometry in a 100 x 100 box: a very dark purple rounded tile and a pink "LP" that shares one stem
        // (the P's bowl above, the L's foot below), drawn 1.15x larger and centred.
        const float SCALE = 1.15f, CX = 54.f, CY = 50.f, RADIUS = 20.f;
        const int SS = 4;                                   // 4 x 4 samples per pixel (smooth edges)
        std::vector<std::uint8_t> px(static_cast<std::size_t>(size) * size * 4, 0);
        for (unsigned py = 0; py < size; ++py)
            for (unsigned pxl = 0; pxl < size; ++pxl) {
                float r = 0.f, g = 0.f, b = 0.f, cover = 0.f;
                for (int sy = 0; sy < SS; ++sy)
                    for (int sx = 0; sx < SS; ++sx) {
                        const float u = (pxl + (sx + 0.5f) / SS) / size * 100.f;
                        const float v = (py + (sy + 0.5f) / SS) / size * 100.f;
                        const float qx = std::min(std::max(u, RADIUS), 100.f - RADIUS);
                        const float qy = std::min(std::max(v, RADIUS), 100.f - RADIUS);
                        if ((u - qx) * (u - qx) + (v - qy) * (v - qy) > RADIUS * RADIUS) continue;   // outside the tile
                        const float x = (u - 50.f) / SCALE + CX, y = (v - 50.f) / SCALE + CY;
                        const float d2 = (x - 62.f) * (x - 62.f) + (y - 38.f) * (y - 38.f);
                        const bool stem = x >= 28.f && x <= 44.f && y >= 20.f && y <= 80.f;
                        const bool outer = (x >= 44.f && x <= 62.f && y >= 20.f && y <= 56.f) || (x > 62.f && d2 <= 18.f * 18.f);
                        const bool hole = (x >= 44.f && x <= 62.f && y >= 29.f && y <= 47.f) || (x > 62.f && d2 <= 9.f * 9.f);
                        const bool foot = x >= 44.f && x <= 80.f && y >= 64.f && y <= 80.f;
                        const bool letter = stem || (outer && !hole) || foot;
                        r += letter ? 255.f : 18.f; g += letter ? 80.f : 8.f; b += letter ? 200.f : 36.f;
                        cover += 1.f;
                    }
                std::uint8_t* p = &px[(static_cast<std::size_t>(py) * size + pxl) * 4];
                if (cover > 0.f) {
                    p[0] = static_cast<std::uint8_t>(r / cover + 0.5f);
                    p[1] = static_cast<std::uint8_t>(g / cover + 0.5f);
                    p[2] = static_cast<std::uint8_t>(b / cover + 0.5f);
                    p[3] = static_cast<std::uint8_t>(255.f * cover / (SS * SS) + 0.5f);
                }
            }
        return px;
    }

} // namespace assets