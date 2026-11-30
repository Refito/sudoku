#pragma once

#include "SudokuGenerator.h"

#include <chrono>
#include <functional>
#include <optional>
#include <vector>

enum class GameResult
{
    Success,
    NoSelection,
    FixedCell,
    EmptyCell,
    NoAttempts,
    Correct,
    Incorrect,
    Incomplete,
    Won,
    Finished,
    NoLogicalMove,
    Replaying,
    NoHistory,
    InvalidValue
};

class Game
{
public:
    explicit Game(Difficulty difficulty);
    Game(const GeneratedPuzzle &generated, Difficulty difficulty, std::function<void()> checkpoint = {});

    void newGame(Difficulty difficulty);
    bool selectCell(int row, int column);
    GameResult enterValue(int value);
    GameResult erase();
    GameResult check();
    GameResult hint();
    GameResult submit();
    GameResult toggleNote(int value);
    GameResult undo();
    GameResult redo();
    bool canUndo() const;
    bool canRedo() const;
    bool beginReplay();
    bool beginLogicalReplay();
    std::size_t replayLength() const;
    bool stepReplay(int direction);
    void endReplay();
    bool isReplaying() const;
    std::size_t replayPosition() const;
    std::size_t historySize() const;
    const CandidateGrid &getNotes() const;
    const CandidateGrid &getCandidates() const;
    const std::optional<LogicalStep> &getLastHint() const;
    const LogicalAnalysis &getAnalysis() const;

    const SudokuBoard &getBoard() const;
    Difficulty getDifficulty() const;
    int getSelectedRow() const;
    int getSelectedColumn() const;
    int getChecksLeft() const;
    int getHintsLeft() const;
    long long getElapsedSeconds() const;
    bool isWon() const;

private:
    struct State
    {
        SudokuBoard board;
        CandidateGrid notes;
        CandidateGrid candidates;
        std::optional<LogicalStep> hint;
    };
    struct Move
    {
        State before;
        State after;
    };
    CandidateGrid notes_{};
    CandidateGrid candidates_{};
    std::optional<LogicalStep> lastHint_;
    LogicalAnalysis analysis_;
    std::vector<Move> history_;
    std::size_t cursor_ = 0;
    std::optional<State> replay_;
    bool logicalReplay_ = false;
    SudokuBoard::Grid initialPuzzle_{};
    std::size_t replayCursor_ = 0;
    State snapshot() const;
    void restore(State state) noexcept;
    void record(State after);
    void editCell(int value);
    State logicalReplayFrame(std::size_t position) const;
    using Clock = std::chrono::steady_clock;

    SudokuBoard board_;
    SudokuBoard::Grid solution_;
    Difficulty difficulty_;
    int selectedRow_ = -1;
    int selectedColumn_ = -1;
    int checksLeft_ = 3;
    int hintsLeft_ = 3;
    bool won_ = false;
    Clock::time_point startedAt_;
    Clock::time_point finishedAt_;

    GameResult selectedCellStatus() const;
};
