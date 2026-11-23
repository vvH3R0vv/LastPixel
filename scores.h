#pragma once
#include <array>
#include <string>
#include <vector>

struct ScoreEntry {
    std::string name;
    int         score = 0;
    int         phase = -1;       // phase the run ended in (0..9), -1 = unknown
    std::string upgrades;         // "id:level,id:level,..." of what the player had
};

// Leaderboards stored in "scores.txt":
//   board 0     = all-phases (random) mode
//   board 1..10 = one board per single-phase mode (TEARS .. DARK)
// File format, one entry per line:  SCORE \t NAME \t BOARD \t PHASE \t UPGRADES
class ScoreManager {
public:
    static constexpr int BOARD_COUNT = 11;

    ScoreManager();

    void load();
    void save() const;

    void addScore(const std::string& name, int score, int board, int phase, const std::string& upgrades);

    const std::vector<ScoreEntry>& getTop(int board) const;

private:
    std::array<std::vector<ScoreEntry>, BOARD_COUNT> boards;

    static constexpr int        TOP_N = 10;
    static constexpr const char FILE_PATH[] = "scores.txt";
};