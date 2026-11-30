#include "Game.h"

#include <stdexcept>
#include <type_traits>
#include <utility>

Game::Game(Difficulty difficulty)
    : Game(SudokuGenerator{}.generate(difficulty), difficulty)
{
}

Game::Game(const GeneratedPuzzle &generated, Difficulty difficulty, std::function<void()> checkpoint)
    : initialPuzzle_(generated.puzzle), board_(generated.puzzle), solution_(generated.solution), difficulty_(difficulty)
{
    SudokuGenerator::validateDifficulty(difficulty);
    SudokuBoard solutionBoard(solution_);
    if (!solutionBoard.isComplete())
    {
        throw std::invalid_argument("The solution must be a complete valid board.");
    }
    for (int row = 0; row < SudokuBoard::Size; ++row)
    {
        for (int column = 0; column < SudokuBoard::Size; ++column)
        {
            int clue = board_.getValue(row, column);
            if (clue != 0 && clue != solution_[row][column])
            {
                throw std::invalid_argument("Puzzle clues do not match the solution.");
            }
        }
    }
    if (SudokuGenerator(checkpoint).countSolutions(board_) != 1)
    {
        throw std::invalid_argument("The game needs a puzzle with one solution.");
    }
    candidates_ = LogicalSolver::candidates(board_);
    analysis_ = LogicalSolver::analyze(board_, checkpoint);
    difficulty_ = SudokuGenerator::rate(analysis_);
    startedAt_ = Clock::now();
    finishedAt_ = startedAt_;
}

void Game::newGame(Difficulty difficulty)
{
    *this = Game(difficulty);
}

bool Game::selectCell(int row, int column)
{
    if (won_ || replay_ || row < 0 || row >= SudokuBoard::Size || column < 0 || column >= SudokuBoard::Size)
    {
        return false;
    }
    selectedRow_ = row;
    selectedColumn_ = column;
    return true;
}

GameResult Game::selectedCellStatus() const
{
    if (replay_)
    {
        return GameResult::Replaying;
    }
    if (won_)
    {
        return GameResult::Finished;
    }
    if (selectedRow_ == -1)
    {
        return GameResult::NoSelection;
    }
    if (board_.isFixed(selectedRow_, selectedColumn_))
    {
        return GameResult::FixedCell;
    }
    return GameResult::Success;
}

GameResult Game::enterValue(int value)
{
    GameResult status = selectedCellStatus();
    if (status != GameResult::Success)
    {
        return status;
    }
    if (value < 1 || value > 9)
    {
        return GameResult::InvalidValue;
    }
    if (board_.getValue(selectedRow_, selectedColumn_) == value)
    {
        return GameResult::Success;
    }

    editCell(value);
    return GameResult::Success;
}

GameResult Game::erase()
{
    GameResult status = selectedCellStatus();
    if (status != GameResult::Success)
    {
        return status;
    }
    int cell = selectedRow_ * SudokuBoard::Size + selectedColumn_;
    if (board_.getValue(selectedRow_, selectedColumn_) == 0 && notes_[cell] == 0)
    {
        return GameResult::Success;
    }

    editCell(0);
    return GameResult::Success;
}

GameResult Game::check()
{
    GameResult status = selectedCellStatus();
    if (status != GameResult::Success)
    {
        return status;
    }
    int value = board_.getValue(selectedRow_, selectedColumn_);
    if (value == 0)
    {
        return GameResult::EmptyCell;
    }
    if (checksLeft_ == 0)
    {
        return GameResult::NoAttempts;
    }
    --checksLeft_;
    return value == solution_[selectedRow_][selectedColumn_]
               ? GameResult::Correct
               : GameResult::Incorrect;
}

GameResult Game::hint()
{
    if (replay_)
    {
        return GameResult::Replaying;
    }
    if (won_)
    {
        return GameResult::Finished;
    }
    if (hintsLeft_ == 0)
    {
        return GameResult::NoAttempts;
    }
    for (int row = 0; row < SudokuBoard::Size; ++row)
    {
        for (int column = 0; column < SudokuBoard::Size; ++column)
        {
            int value = board_.getValue(row, column);
            if (value != 0 && value != solution_[row][column])
            {
                return GameResult::Incorrect;
            }
        }
    }

    auto step = LogicalSolver::next(board_, candidates_);
    if (!step)
    {
        return GameResult::NoLogicalMove;
    }
    auto after = snapshot();
    LogicalSolver::apply(after.board, after.candidates, *step);
    after.hint = step;
    if (step->cell >= 0)
        after.notes[step->cell] = 0;
    record(std::move(after));
    if (step->cell >= 0)
    {
        selectedRow_ = step->cell / SudokuBoard::Size;
        selectedColumn_ = step->cell % SudokuBoard::Size;
    }
    --hintsLeft_;
    return GameResult::Success;
}

GameResult Game::submit()
{
    if (replay_)
    {
        return GameResult::Replaying;
    }
    if (won_)
    {
        return GameResult::Finished;
    }
    for (int row = 0; row < SudokuBoard::Size; ++row)
    {
        for (int column = 0; column < SudokuBoard::Size; ++column)
        {
            if (board_.getValue(row, column) == 0)
            {
                return GameResult::Incomplete;
            }
        }
    }
    if (!board_.isComplete())
    {
        return GameResult::Incorrect;
    }
    won_ = true;
    finishedAt_ = Clock::now();
    return GameResult::Won;
}

const SudokuBoard &Game::getBoard() const
{
    return replay_ ? replay_->board : board_;
}

Difficulty Game::getDifficulty() const
{
    return difficulty_;
}

int Game::getSelectedRow() const
{
    return selectedRow_;
}

int Game::getSelectedColumn() const
{
    return selectedColumn_;
}

int Game::getChecksLeft() const
{
    return checksLeft_;
}

int Game::getHintsLeft() const
{
    return hintsLeft_;
}

bool Game::isWon() const
{
    return won_;
}

long long Game::getElapsedSeconds() const
{
    auto end = won_ ? finishedAt_ : Clock::now();
    return std::chrono::duration_cast<std::chrono::seconds>(end - startedAt_).count();
}

Game::State Game::snapshot() const
{
    return {board_, notes_, candidates_, lastHint_};
}

void Game::restore(State state) noexcept
{
    board_ = state.board;
    notes_ = state.notes;
    candidates_ = state.candidates;
    lastHint_ = std::move(state.hint);
}

void Game::editCell(int value)
{
    auto after = snapshot();
    after.board.setValue(selectedRow_, selectedColumn_, value);
    after.notes[selectedRow_ * SudokuBoard::Size + selectedColumn_] = 0;
    after.candidates = LogicalSolver::candidates(after.board);
    after.hint.reset();
    record(std::move(after));
}

void Game::record(State after)
{
    static_assert(std::is_nothrow_move_constructible_v<Move> &&
                  std::is_nothrow_move_assignable_v<Move>);
    Move move{snapshot(), after};
    if (cursor_ == history_.size())
        history_.push_back(std::move(move));
    else
    {
        history_[cursor_] = std::move(move);
        history_.erase(history_.begin() + cursor_ + 1, history_.end());
    }
    restore(std::move(after));
    ++cursor_;
}

GameResult Game::toggleNote(int value)
{
    auto status = selectedCellStatus();
    if (status != GameResult::Success)
    {
        return status;
    }
    if (value < 1 || value > 9)
    {
        return GameResult::InvalidValue;
    }
    if (board_.getValue(selectedRow_, selectedColumn_) != 0)
    {
        return GameResult::InvalidValue;
    }
    auto after = snapshot();
    after.notes[selectedRow_ * SudokuBoard::Size + selectedColumn_] ^= static_cast<CandidateMask>(1u << value);
    after.hint.reset();
    record(std::move(after));
    return GameResult::Success;
}

bool Game::canUndo() const
{
    return !won_ && !replay_ && cursor_ > 0;
}

bool Game::canRedo() const
{
    return !won_ && !replay_ && cursor_ < history_.size();
}

GameResult Game::undo()
{
    if (replay_)
    {
        return GameResult::Replaying;
    }
    if (won_)
    {
        return GameResult::Finished;
    }
    if (!canUndo())
    {
        return GameResult::NoHistory;
    }
    restore(history_[cursor_ - 1].before);
    --cursor_;
    return GameResult::Success;
}

GameResult Game::redo()
{
    if (replay_)
    {
        return GameResult::Replaying;
    }
    if (won_)
    {
        return GameResult::Finished;
    }
    if (!canRedo())
    {
        return GameResult::NoHistory;
    }
    restore(history_[cursor_].after);
    ++cursor_;
    return GameResult::Success;
}

bool Game::beginReplay()
{
    if (history_.empty() || cursor_ == 0)
    {
        return false;
    }
    replay_ = State(history_.front().before);
    logicalReplay_ = false;
    replayCursor_ = 0;
    return true;
}

bool Game::stepReplay(int direction)
{
    if (!replay_ || (direction != -1 && direction != 1))
    {
        return false;
    }
    bool atStart = direction < 0 && replayCursor_ == 0;
    bool atEnd = direction > 0 && replayCursor_ == replayLength();
    if (atStart || atEnd)
    {
        return false;
    }
    auto position = direction < 0 ? replayCursor_ - 1 : replayCursor_ + 1;
    if (logicalReplay_)
        replay_ = logicalReplayFrame(position);
    else
        replay_ = State(position == 0 ? history_.front().before : history_[position - 1].after);
    replayCursor_ = position;
    return true;
}

bool Game::beginLogicalReplay()
{
    if (analysis_.steps.empty())
    {
        return false;
    }
    replay_ = logicalReplayFrame(0);
    logicalReplay_ = true;
    replayCursor_ = 0;
    return true;
}

Game::State Game::logicalReplayFrame(std::size_t position) const
{
    SudokuBoard initial(initialPuzzle_);
    State frame{initial, {}, LogicalSolver::candidates(initial), {}};
    for (std::size_t index = 0; index < position; ++index)
    {
        const auto &step = analysis_.steps[index];
        LogicalSolver::apply(frame.board, frame.candidates, step);
        frame.hint = step;
    }
    return frame;
}

std::size_t Game::replayLength() const
{
    return logicalReplay_ ? analysis_.steps.size() : cursor_;
}

void Game::endReplay()
{
    replay_.reset();
    logicalReplay_ = false;
}

bool Game::isReplaying() const
{
    return replay_.has_value();
}

std::size_t Game::replayPosition() const
{
    return replayCursor_;
}

std::size_t Game::historySize() const
{
    return cursor_;
}

const CandidateGrid &Game::getNotes() const
{
    return replay_ ? replay_->notes : notes_;
}

const CandidateGrid &Game::getCandidates() const
{
    return replay_ ? replay_->candidates : candidates_;
}

const std::optional<LogicalStep> &Game::getLastHint() const
{
    return replay_ ? replay_->hint : lastHint_;
}

const LogicalAnalysis &Game::getAnalysis() const
{
    return analysis_;
}
