#pragma once

#include "Game.h"

#include <string>

enum class Language
{
    English,
    Bulgarian
};

enum class TextKey
{
    Title,
    Subtitle,
    ChooseDifficulty,
    UniqueSolution,
    Easy,
    Medium,
    Hard,
    Expert,
    NewGame,
    ResumeGame,
    Check,
    Erase,
    Hint,
    Submit,
    LanguageCode,
    DifficultyLabel,
    TimeLabel,
    Completed,
    NextMove,
    InputHelp,
    KeyboardHelp,
    Generating,
    GenerationFailed,
    ChooseToStart,
    ChooseOrResume,
    SelectThenEnter,
    PuzzleCompleted,
    Done,
    NoSelection,
    FixedCell,
    EmptyCell,
    NoAttempts,
    Correct,
    Incorrect,
    Incomplete,
    Won,
    Finished,
    InvalidValue,
    BestTimes,
    BestTime,
    NoRecord,
    NewBestTime,
    ScoresLoadFailed,
    ScoresSaveFailed,
    Undo,
    Redo,
    Notes,
    Replay,
    ExitReplay,
    Previous,
    Next,
    Cancel,
    NoLogicalMove,
    Replaying,
    NoHistory,
    LogicalHelp,
    TraceLabel,
    SolverTrace,
    Count
};

class Localization
{
public:
    explicit Localization(Language language = Language::English);

    Language getLanguage() const;
    void toggleLanguage();
    std::string get(TextKey key) const;
    std::string explain(const LogicalStep &step) const;
    static TextKey difficultyKey(Difficulty difficulty);
    static TextKey resultKey(GameResult result);

private:
    Language language_;
};
