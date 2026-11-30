#pragma once

#include "SudokuGenerator.h"

#include <array>
#include <filesystem>
#include <optional>

class ScoreManager
{
public:
    explicit ScoreManager(const std::filesystem::path &filePath);

    bool load();
    bool save() const;
    bool recordTime(Difficulty difficulty, long long seconds);
    std::optional<long long> getBestTime(Difficulty difficulty) const;

private:
    std::filesystem::path filePath_;
    std::array<std::optional<long long>, 4> bestTimes_{};

    static int difficultyIndex(Difficulty difficulty);
};
