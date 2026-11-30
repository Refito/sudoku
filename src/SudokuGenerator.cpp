#include "SudokuGenerator.h"

#include <algorithm>
#include <array>
#include <numeric>
#include <stdexcept>

SudokuGenerator::SudokuGenerator() : random_(std::random_device{}()) {}

SudokuGenerator::SudokuGenerator(unsigned int seed) : random_(seed) {}

SudokuGenerator::SudokuGenerator(std::function<void()> checkpoint)
    : random_(std::random_device{}()), checkpoint_(std::move(checkpoint)) {}

void SudokuGenerator::checkpoint() const
{
    if (checkpoint_)
        checkpoint_();
}

Difficulty SudokuGenerator::rate(const LogicalAnalysis &analysis)
{
    if (!analysis.solved || analysis.hardest == Technique::XWing)
        return Difficulty::Expert;
    if (analysis.hardest == Technique::NakedPair)
        return Difficulty::Hard;
    if (analysis.hardest == Technique::HiddenSingle)
        return Difficulty::Medium;
    return Difficulty::Easy;
}

bool SudokuGenerator::hasValidEntries(const SudokuBoard &board) const
{
    for (int row = 0; row < SudokuBoard::Size; ++row)
    {
        for (int column = 0; column < SudokuBoard::Size; ++column)
        {
            int value = board.getValue(row, column);
            if (value != 0 && !board.isValidPlacement(row, column, value))
            {
                return false;
            }
        }
    }
    return true;
}

bool SudokuGenerator::findEmptyCell(const SudokuBoard &board, int &row, int &column) const
{
    checkpoint();
    int fewestOptions = SudokuBoard::Size + 1;
    bool found = false;
    for (int r = 0; r < SudokuBoard::Size; ++r)
    {
        for (int c = 0; c < SudokuBoard::Size; ++c)
        {
            if (board.getValue(r, c) != 0)
            {
                continue;
            }
            int options = 0;
            for (int value = 1; value <= 9; ++value)
            {
                if (board.isValidPlacement(r, c, value))
                {
                    ++options;
                }
            }
            if (options < fewestOptions)
            {
                fewestOptions = options;
                row = r;
                column = c;
                found = true;
                if (options == 0)
                {
                    return true;
                }
            }
        }
    }
    return found;
}

bool SudokuGenerator::fillBoard(SudokuBoard &board, DigitOrder order)
{
    int row = 0;
    int column = 0;
    if (!findEmptyCell(board, row, column))
    {
        return true;
    }

    std::array<int, 9> values{1, 2, 3, 4, 5, 6, 7, 8, 9};
    if (order == DigitOrder::Shuffled)
    {
        std::shuffle(values.begin(), values.end(), random_);
    }
    for (int value : values)
    {
        if (board.isValidPlacement(row, column, value))
        {
            board.setValue(row, column, value);
            if (fillBoard(board, order))
            {
                return true;
            }
            board.eraseValue(row, column);
        }
    }
    return false;
}

bool SudokuGenerator::solve(SudokuBoard &board)
{
    if (!hasValidEntries(board))
    {
        return false;
    }
    SudokuBoard copy = board;
    if (!fillBoard(copy, DigitOrder::Ascending))
    {
        return false;
    }
    board = copy;
    return true;
}

int SudokuGenerator::countRecursive(SudokuBoard &board, int limit) const
{
    int row = 0;
    int column = 0;
    if (!findEmptyCell(board, row, column))
    {
        return 1;
    }

    int count = 0;
    for (int value = 1; value <= 9; ++value)
    {
        if (board.isValidPlacement(row, column, value))
        {
            board.setValue(row, column, value);
            count += countRecursive(board, limit - count);
            board.eraseValue(row, column);
            if (count >= limit)
            {
                return count;
            }
        }
    }
    return count;
}

int SudokuGenerator::countSolutions(const SudokuBoard &board, int limit) const
{
    if (limit < 1)
    {
        throw std::invalid_argument("Solution limit must be positive.");
    }
    if (!hasValidEntries(board))
    {
        return 0;
    }
    SudokuBoard copy = board;
    return countRecursive(copy, limit);
}

void SudokuGenerator::validateDifficulty(Difficulty difficulty)
{
    switch (difficulty)
    {
    case Difficulty::Easy:
    case Difficulty::Medium:
    case Difficulty::Hard:
    case Difficulty::Expert:
        return;
    }
    throw std::invalid_argument("Unknown difficulty.");
}

GeneratedPuzzle SudokuGenerator::generate(Difficulty difficulty)
{
    validateDifficulty(difficulty);
    for (int attempt = 0; attempt < 300; ++attempt)
    {
        SudokuBoard board;
        fillBoard(board, DigitOrder::Shuffled);
        SudokuBoard::Grid solution = board.getGrid();

        std::array<int, SudokuBoard::Size * SudokuBoard::Size> positions{};
        std::iota(positions.begin(), positions.end(), 0);
        std::shuffle(positions.begin(), positions.end(), random_);
        int clues = static_cast<int>(positions.size());
        for (int position : positions)
        {
            int row = position / SudokuBoard::Size;
            int column = position % SudokuBoard::Size;
            int previous = board.getValue(row, column);
            board.eraseValue(row, column);
            if (countSolutions(board) == 1)
            {
                --clues;
            }
            else
            {
                board.setValue(row, column, previous);
            }
            if (clues <= 50 && rate(LogicalSolver::analyze(board, checkpoint_)) == difficulty)
                return {board.getGrid(), solution};
        }
    }
    throw std::runtime_error("Could not generate the requested logical difficulty. Try again.");
}
