#include "TestSupport.h"
#include "ScoreManager.h"

#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

class TestDirectory
{
public:
    TestDirectory()
    {
        auto id = std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = std::filesystem::temp_directory_path() / ("sudoku-scores-" + std::to_string(id));
        require(std::filesystem::create_directory(path_), "Cannot create test directory.");
    }
    TestDirectory(const TestDirectory &) = delete;
    TestDirectory &operator=(const TestDirectory &) = delete;

    ~TestDirectory()
    {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }
    const std::filesystem::path &getPath() const { return path_; }

private:
    std::filesystem::path path_;
};

int main()
{
    try
    {
        TestDirectory directory;
        auto path = directory.getPath() / "data/high_scores.txt";
        ScoreManager scores(path);
        require(scores.load(), "Missing file should be a normal first start.");
        require(!scores.getBestTime(Difficulty::Easy), "Missing record should not be zero.");
        require(!std::filesystem::exists(path), "Loading should not create a file.");
        require(scores.recordTime(Difficulty::Easy, 125), "First record rejected.");
        require(!scores.recordTime(Difficulty::Easy, 150), "Slower time replaced record.");
        require(!scores.recordTime(Difficulty::Easy, 125), "Equal time counted as a new record.");
        require(scores.recordTime(Difficulty::Easy, 99), "Faster time rejected.");
        require(scores.recordTime(Difficulty::Medium, 250), "Medium record rejected.");
        require(scores.recordTime(Difficulty::Hard, 3600), "Hard record rejected.");
        require(scores.save(), "Could not save scores.");

        ScoreManager reloaded(path);
        require(reloaded.load(), "Could not load saved scores.");
        require(reloaded.getBestTime(Difficulty::Easy) == 99, "Easy record changed on disk.");
        require(reloaded.getBestTime(Difficulty::Medium) == 250, "Levels were mixed.");
        require(reloaded.getBestTime(Difficulty::Hard) == 3600, "Long game time changed.");
        require(!reloaded.getBestTime(Difficulty::Expert), "Absent record was not preserved.");
        require(reloaded.recordTime(Difficulty::Expert, 0), "Zero-second completion rejected.");
        require(reloaded.save() && scores.load(), "Reload after overwrite failed.");
        require(scores.getBestTime(Difficulty::Expert) == 0, "Zero confused with missing record.");

        bool rejected = false;
        try
        {
            scores.recordTime(Difficulty::Easy, -1);
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        require(rejected && scores.getBestTime(Difficulty::Easy) == 99, "Negative time accepted.");

        const std::string invalidFiles[]{
            "",
            "SUDOKU_SCORES 2\nEasy 1\nMedium 2\nHard 3\nExpert 4\n",
            "SUDOKU_SCORES 1\nEasy 1\nMedium 2\n",
            "SUDOKU_SCORES 1\nEasy 1\nEasy 2\nHard 3\nExpert 4\n",
            "SUDOKU_SCORES 1\nEasy -2\nMedium 2\nHard 3\nExpert 4\n",
            "SUDOKU_SCORES 1\nEasy abc\nMedium 2\nHard 3\nExpert 4\n",
            "SUDOKU_SCORES 1\nEasy 99999999999999999999999\nMedium 2\nHard 3\nExpert 4\n",
            "SUDOKU_SCORES 1\nEasy 1\nMedium 2\nHard 3\nExpert 4\nextra"};
        for (const auto &content : invalidFiles)
        {
            {
                std::ofstream file(path);
                file << content;
            }
            require(!scores.load(), "Corrupt file accepted.");
            require(scores.getBestTime(Difficulty::Easy) == 99, "Failed load changed old records.");
            ScoreManager fresh(path);
            require(!fresh.load() && !fresh.getBestTime(Difficulty::Easy), "Partial corrupt records loaded.");
        }
        auto occupied = path;
        occupied += ".saving-0";
        require(std::filesystem::create_directory(occupied), "Cannot simulate an interrupted save.");
        require(scores.save(), "Could not replace corrupt file.");
        require(std::filesystem::is_directory(occupied), "Save removed another staging directory.");
        require(reloaded.load() && reloaded.getBestTime(Difficulty::Easy) == 99, "Recovery failed.");

        ScoreManager directoryAsFile(directory.getPath());
        require(!directoryAsFile.load(), "Directory accepted as score file.");
        require(!directoryAsFile.save(), "Writing to directory must report failure.");
        ScoreManager blockedParent(path / "child.txt");
        require(!blockedParent.save(), "A file cannot be used as a parent directory.");

        std::filesystem::remove(path);
        require(scores.load() && !scores.getBestTime(Difficulty::Easy), "Missing file should reset records.");
        std::cout << "All score tests passed.\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << "Test failed: " << error.what() << '\n';
        return 1;
    }
}
