#include "scores.h"
#include <fstream>
#include <algorithm>

// Names are stored as CAPS with no spaces
static std::string normalizeName(const std::string& in) {
    std::string out;
    for (char c : in) {
        if (c == ' ') continue;
        out += (c >= 'a' && c <= 'z') ? static_cast<char>(c - 32) : c;
    }
    return out;
}

static std::vector<std::string> splitTabs(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : line) {
        if (c == '\t') { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}

ScoreManager::ScoreManager() {
    load();
}

void ScoreManager::load() {
    for (auto& b : boards) b.clear();
    std::ifstream f(FILE_PATH);
    if (!f) return;

    std::string line;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        std::vector<std::string> p = splitTabs(line);
        if (p.size() < 2) continue;
        try {
            ScoreEntry e;
            e.score = std::stoi(p[0]);
            e.name = normalizeName(p[1]);
            int board = (p.size() > 2 && !p[2].empty()) ? std::stoi(p[2]) : 0;   // old files: all-phases board
            e.phase = (p.size() > 3 && !p[3].empty()) ? std::stoi(p[3]) : -1;
            e.upgrades = (p.size() > 4) ? p[4] : std::string();
            if (e.name.empty()) continue;
            if (board < 0 || board >= BOARD_COUNT) board = 0;
            boards[board].push_back(e);
        }
        catch (...) {}
    }
    for (auto& b : boards) {
        std::sort(b.begin(), b.end(),
            [](const ScoreEntry& x, const ScoreEntry& y) { return x.score > y.score; });
        if (static_cast<int>(b.size()) > TOP_N) b.resize(TOP_N);
    }
}

void ScoreManager::save() const {
    std::ofstream f(FILE_PATH);
    for (int bi = 0; bi < BOARD_COUNT; ++bi)
        for (const auto& e : boards[bi])
            f << e.score << '\t' << e.name << '\t' << bi << '\t' << e.phase << '\t' << e.upgrades << '\n';
}

void ScoreManager::addScore(const std::string& name, int score, int board, int phase, const std::string& upgrades) {
    std::string clean = normalizeName(name);
    if (clean == "DELETE") return;
    if (board < 0 || board >= BOARD_COUNT) board = 0;
    ScoreEntry e;
    e.name = clean.empty() ? "???" : clean;
    e.score = score;
    e.phase = phase;
    e.upgrades = upgrades;
    auto& b = boards[board];
    b.push_back(e);
    std::sort(b.begin(), b.end(),
        [](const ScoreEntry& x, const ScoreEntry& y) { return x.score > y.score; });
    if (static_cast<int>(b.size()) > TOP_N) b.resize(TOP_N);
    save();
}

const std::vector<ScoreEntry>& ScoreManager::getTop(int board) const {
    if (board < 0 || board >= BOARD_COUNT) board = 0;
    return boards[board];
}