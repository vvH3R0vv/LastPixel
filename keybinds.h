#pragma once
// Rebindable controls, shared by the game, player and menu.
// Header-only on purpose: no extra .cpp to add to the project.
// Bindings are saved to "keybinds.txt" next to the executable.

#include <SFML/Window.hpp>
#include <array>
#include <string>
#include <fstream>

enum class Act {
    MOVE_UP, MOVE_DOWN, MOVE_LEFT, MOVE_RIGHT,
    ACTIVE, UPGRADES,
    PAUSE, MUTE,
    COUNT
};
inline constexpr int ACT_COUNT = static_cast<int>(Act::COUNT);

namespace keys {

    using K = sf::Keyboard::Key;
    using Bindings = std::array<K, ACT_COUNT>;

    inline const Bindings& defaults() {
        static const Bindings d = { K::W, K::S, K::A, K::D,
                                    K::Space, K::U,
                                    K::P, K::M };
        return d;
    }
    inline Bindings& bind() {
        static Bindings b = defaults();
        return b;
    }

    inline const char* actionName(int i) {
        static const char* n[ACT_COUNT] = {
            "MOVE UP", "MOVE DOWN", "MOVE LEFT", "MOVE RIGHT",
            "ACTIVE ABILITY", "UPGRADE SCREEN",
            "PAUSE", "MUTE" };
        return n[i];
    }

    inline K    get(Act a) { return bind()[static_cast<int>(a)]; }
    inline bool down(Act a) { return sf::Keyboard::isKeyPressed(get(a)); }

    // Keys that can't be bound: menu/UI keys and the 1-6 upgrade-card keys.
    inline bool reserved(K k) {
        if (k == K::Unknown || k == K::Escape || k == K::Enter ||
            k == K::Tab || k == K::Backspace) return true;
        int v = static_cast<int>(k);
        return v >= static_cast<int>(K::Num1) && v <= static_cast<int>(K::Num7);
    }

    inline std::string keyName(K k) {
        int v = static_cast<int>(k);
        if (v >= static_cast<int>(K::A) && v <= static_cast<int>(K::Z))
            return std::string(1, static_cast<char>('A' + (v - static_cast<int>(K::A))));
        if (v >= static_cast<int>(K::Num0) && v <= static_cast<int>(K::Num9))
            return std::string(1, static_cast<char>('0' + (v - static_cast<int>(K::Num0))));
        if (v >= static_cast<int>(K::Numpad0) && v <= static_cast<int>(K::Numpad9))
            return "NUM " + std::string(1, static_cast<char>('0' + (v - static_cast<int>(K::Numpad0))));
        if (v >= static_cast<int>(K::F1) && v <= static_cast<int>(K::F12))
            return "F" + std::to_string(v - static_cast<int>(K::F1) + 1);
        switch (k) {
        case K::Space:    return "SPACE";
        case K::Left:     return "LEFT";
        case K::Right:    return "RIGHT";
        case K::Up:       return "UP";
        case K::Down:     return "DOWN";
        case K::LShift:   return "L-SHIFT";
        case K::RShift:   return "R-SHIFT";
        case K::LControl: return "L-CTRL";
        case K::RControl: return "R-CTRL";
        case K::LAlt:     return "L-ALT";
        case K::RAlt:     return "R-ALT";
        default:          return "KEY " + std::to_string(v);
        }
    }

    inline const char* filePath() { return "keybinds.txt"; }

    inline void save() {
        std::ofstream f(filePath());
        for (int i = 0; i < ACT_COUNT; ++i)
            f << actionName(i) << '=' << static_cast<int>(bind()[i]) << '\n';
    }

    inline void load() {
        std::ifstream f(filePath());
        if (!f) return;
        // Old files used the action's position (0..10) instead of its name.
        static const int legacy[11] = {
            static_cast<int>(Act::MOVE_UP), static_cast<int>(Act::MOVE_DOWN),
            static_cast<int>(Act::MOVE_LEFT), static_cast<int>(Act::MOVE_RIGHT),
            -1, -1, -1, -1, -1,    // the old per-ability keys no longer exist
            static_cast<int>(Act::PAUSE), static_cast<int>(Act::MUTE) };

        Bindings tmp = defaults();
        std::string line;
        while (std::getline(f, line)) {
            auto eq = line.find('=');
            if (eq == std::string::npos) continue;
            try {
                std::string name = line.substr(0, eq);
                int val = std::stoi(line.substr(eq + 1));
                if (val < 0 || val > static_cast<int>(K::F15)) continue;
                if (reserved(static_cast<K>(val))) continue;

                int idx = -1;
                for (int i = 0; i < ACT_COUNT; ++i)
                    if (name == actionName(i)) { idx = i; break; }
                if (idx < 0 && !name.empty() && name.find_first_not_of("0123456789") == std::string::npos) {
                    int old = std::stoi(name);
                    if (old >= 0 && old < 11) idx = legacy[old];
                }
                if (idx >= 0) tmp[idx] = static_cast<K>(val);
            }
            catch (...) {}
        }
        // Reject the file if it contains duplicate keys
        for (int i = 0; i < ACT_COUNT; ++i)
            for (int j = i + 1; j < ACT_COUNT; ++j)
                if (tmp[i] == tmp[j]) return;
        bind() = tmp;
    }

    // Bind `k` to action `act`. If another action already uses `k`, the two swap.
    inline bool set(int act, K k) {
        if (act < 0 || act >= ACT_COUNT || reserved(k)) return false;
        Bindings& b = bind();
        for (int i = 0; i < ACT_COUNT; ++i)
            if (i != act && b[i] == k) { b[i] = b[act]; break; }
        b[act] = k;
        save();
        return true;
    }

    inline void resetOne(int act) {
        if (act < 0 || act >= ACT_COUNT) return;
        K d = defaults()[act];
        Bindings& b = bind();
        for (int i = 0; i < ACT_COUNT; ++i)
            if (i != act && b[i] == d) { b[i] = b[act]; break; }
        b[act] = d;
        save();
    }

    inline void resetAll() {
        bind() = defaults();
        save();
    }

} // namespace keys