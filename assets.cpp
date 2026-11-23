#include "assets.h"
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

} // namespace assets