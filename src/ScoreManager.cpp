#include "ScoreManager.h"

#include <fstream>
#include <stdexcept>
#include <string>

namespace
{
    constexpr const char *LevelNames[]{"Easy", "Medium", "Hard", "Expert"};
}

ScoreManager::ScoreManager(const std::filesystem::path &filePath) : filePath_(filePath) {}

int ScoreManager::difficultyIndex(Difficulty difficulty)
{
    switch (difficulty)
    {
    case Difficulty::Easy:
        return 0;
    case Difficulty::Medium:
        return 1;
    case Difficulty::Hard:
        return 2;
    case Difficulty::Expert:
        return 3;
    }
    throw std::invalid_argument("Unknown difficulty.");
}

std::optional<long long> ScoreManager::getBestTime(Difficulty difficulty) const
{
    return bestTimes_[difficultyIndex(difficulty)];
}

bool ScoreManager::recordTime(Difficulty difficulty, long long seconds)
{
    int index = difficultyIndex(difficulty);
    if (seconds < 0)
        throw std::invalid_argument("Time cannot be negative.");
    if (bestTimes_[index] && seconds >= *bestTimes_[index])
        return false;
    bestTimes_[index] = seconds;
    return true;
}

bool ScoreManager::load()
{
    std::error_code error;
    bool exists = std::filesystem::exists(filePath_, error);
    if (error)
        return false;
    if (!exists)
    {
        bestTimes_ = {};
        return true;
    }

    std::ifstream file(filePath_);
    std::string header;
    int version = 0;
    if (!(file >> header >> version) || header != "SUDOKU_SCORES" || version != 1)
        return false;

    std::array<std::optional<long long>, 4> loaded{};
    for (int index = 0; index < 4; ++index)
    {
        std::string level;
        long long seconds = 0;
        if (!(file >> level >> seconds) || level != LevelNames[index] || seconds < -1)
            return false;
        if (seconds >= 0)
            loaded[index] = seconds;
    }
    std::string extra;
    if (file >> extra)
        return false;
    if (!file.eof() || file.bad())
        return false;
    bestTimes_ = loaded;
    return true;
}

bool ScoreManager::save() const
{
    std::error_code error;
    if (!filePath_.parent_path().empty())
    {
        std::filesystem::create_directories(filePath_.parent_path(), error);
        if (error)
            return false;
    }
    std::filesystem::path staging;
    std::filesystem::path stagedPath;
    for (unsigned int suffix = 0;; ++suffix)
    {
        staging = filePath_;
        staging += ".saving-" + std::to_string(suffix);
        stagedPath = staging / "scores";
        if (std::filesystem::create_directory(staging, error))
            break;
        if (error && error != std::errc::file_exists)
            return false;
    }
    struct StagedFile
    {
        const std::filesystem::path &directory;
        const std::filesystem::path &path;
        ~StagedFile()
        {
            std::error_code ignored;
            std::filesystem::remove(path, ignored);
            std::filesystem::remove(directory, ignored);
        }
    } temporary{staging, stagedPath};

    std::ofstream file(temporary.path);
    if (!file)
        return false;
    file << "SUDOKU_SCORES 1\n";
    for (int index = 0; index < 4; ++index)
        file << LevelNames[index] << ' ' << bestTimes_[index].value_or(-1) << '\n';
    file.close();
    if (file.fail())
        return false;
    std::filesystem::rename(temporary.path, filePath_, error);
    return !error;
}
