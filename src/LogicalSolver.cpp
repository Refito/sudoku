#include "LogicalSolver.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace
{
    constexpr int Size = SudokuBoard::Size;
    constexpr int BoxSize = 3;
    constexpr int CellCount = Size * Size;
    constexpr int RowUnits = 0;
    constexpr int ColumnUnits = Size;
    constexpr int BoxUnits = 2 * Size;

    CandidateMask digitBit(int value)
    {
        return static_cast<CandidateMask>(1u << value);
    }

    int countBits(CandidateMask mask)
    {
        int count = 0;
        while (mask != 0)
        {
            mask &= mask - 1;
            ++count;
        }
        return count;
    }

    const std::array<std::array<int, Size>, 3 * Size> &units()
    {
        static const auto boardUnits = []
        {
            std::array<std::array<int, Size>, 3 * Size> result{};
            for (int unit = 0; unit < Size; ++unit)
            {
                int boxRow = (unit / BoxSize) * BoxSize;
                int boxColumn = (unit % BoxSize) * BoxSize;
                for (int offset = 0; offset < Size; ++offset)
                {
                    result[RowUnits + unit][offset] = unit * Size + offset;
                    result[ColumnUnits + unit][offset] = offset * Size + unit;

                    int row = boxRow + offset / BoxSize;
                    int column = boxColumn + offset % BoxSize;
                    result[BoxUnits + unit][offset] = row * Size + column;
                }
            }
            return result;
        }();
        return boardUnits;
    }

    std::optional<LogicalStep> findNakedSingle(const CandidateGrid &candidates)
    {
        for (int cell = 0; cell < CellCount; ++cell)
        {
            if (countBits(candidates[cell]) != 1)
            {
                continue;
            }
            for (int value = 1; value <= Size; ++value)
            {
                if (candidates[cell] & digitBit(value))
                {
                    return LogicalStep{Technique::NakedSingle, {cell}, cell, value, {}};
                }
            }
        }
        return std::nullopt;
    }

    std::optional<LogicalStep> findHiddenSingle(const CandidateGrid &candidates)
    {
        for (const auto &unit : units())
        {
            for (int value = 1; value <= Size; ++value)
            {
                int target = -1;
                int matches = 0;
                for (int cell : unit)
                {
                    if (candidates[cell] & digitBit(value))
                    {
                        target = cell;
                        ++matches;
                    }
                }
                if (matches == 1)
                {
                    return LogicalStep{
                        Technique::HiddenSingle, {unit.begin(), unit.end()}, target, value, {}};
                }
            }
        }
        return std::nullopt;
    }

    std::optional<LogicalStep> findNakedPair(const CandidateGrid &candidates)
    {
        for (const auto &unit : units())
        {
            for (int index = 0; index < Size; ++index)
            {
                int firstCell = unit[index];
                CandidateMask pair = candidates[firstCell];
                if (countBits(pair) != 2)
                {
                    continue;
                }

                int secondCell = -1;
                int matches = 1;
                for (int other = 0; other < Size; ++other)
                {
                    if (other != index && candidates[unit[other]] == pair)
                    {
                        secondCell = unit[other];
                        ++matches;
                    }
                }
                if (matches != 2)
                {
                    continue;
                }

                LogicalStep step{Technique::NakedPair, {firstCell, secondCell}, -1, 0, {}, pair};
                for (int cell : unit)
                {
                    if (cell == firstCell || cell == secondCell)
                    {
                        continue;
                    }
                    CandidateMask removable = candidates[cell] & pair;
                    for (int value = 1; value <= Size; ++value)
                    {
                        if (removable & digitBit(value))
                        {
                            step.eliminations.push_back({cell, value});
                        }
                    }
                }
                if (!step.eliminations.empty())
                {
                    return step;
                }
            }
        }
        return std::nullopt;
    }

    std::optional<LogicalStep> findXWing(const CandidateGrid &candidates, int unitOffset)
    {
        const auto &boardUnits = units();
        for (int value = 1; value <= Size; ++value)
        {
            CandidateMask digit = digitBit(value);
            std::array<CandidateMask, Size> positions{};
            for (int line = 0; line < Size; ++line)
            {
                for (int position = 0; position < Size; ++position)
                {
                    int cell = boardUnits[unitOffset + line][position];
                    if (candidates[cell] & digit)
                    {
                        positions[line] |= static_cast<CandidateMask>(1u << position);
                    }
                }
            }

            for (int first = 0; first < Size; ++first)
            {
                if (countBits(positions[first]) != 2)
                {
                    continue;
                }
                for (int second = first + 1; second < Size; ++second)
                {
                    if (positions[first] != positions[second])
                    {
                        continue;
                    }

                    LogicalStep step{Technique::XWing, {}, -1, value, {}};
                    for (int position = 0; position < Size; ++position)
                    {
                        if (!(positions[first] & (1u << position)))
                        {
                            continue;
                        }

                        step.cells.push_back(boardUnits[unitOffset + first][position]);
                        step.cells.push_back(boardUnits[unitOffset + second][position]);
                        for (int line = 0; line < Size; ++line)
                        {
                            int cell = boardUnits[unitOffset + line][position];
                            if (line != first && line != second && (candidates[cell] & digit))
                            {
                                step.eliminations.push_back({cell, value});
                            }
                        }
                    }
                    if (!step.eliminations.empty())
                    {
                        return step;
                    }
                }
            }
        }
        return std::nullopt;
    }
}

CandidateGrid LogicalSolver::candidates(const SudokuBoard &board)
{
    CandidateGrid result{};
    for (int cell = 0; cell < CellCount; ++cell)
    {
        int row = cell / Size;
        int column = cell % Size;
        if (board.getValue(row, column) != 0)
        {
            continue;
        }
        for (int value = 1; value <= Size; ++value)
        {
            if (board.isValidPlacement(row, column, value))
            {
                result[cell] |= digitBit(value);
            }
        }
    }
    return result;
}

std::optional<LogicalStep> LogicalSolver::next(
    const SudokuBoard &board, const CandidateGrid &candidates)
{
    for (int cell = 0; cell < CellCount; ++cell)
    {
        if (board.getValue(cell / Size, cell % Size) == 0 && candidates[cell] == 0)
        {
            return std::nullopt;
        }
    }

    if (auto step = findNakedSingle(candidates))
    {
        return step;
    }
    if (auto step = findHiddenSingle(candidates))
    {
        return step;
    }
    if (auto step = findNakedPair(candidates))
    {
        return step;
    }
    if (auto step = findXWing(candidates, RowUnits))
    {
        return step;
    }
    return findXWing(candidates, ColumnUnits);
}

void LogicalSolver::apply(SudokuBoard &board, CandidateGrid &candidates, const LogicalStep &step)
{
    if (step.cell < -1 || step.cell >= CellCount)
        throw std::invalid_argument("Invalid placement cell.");
    if (step.cell >= 0)
    {
        if (step.value < 1 || step.value > Size ||
            board.getValue(step.cell / Size, step.cell % Size) != 0 ||
            !(candidates[step.cell] & digitBit(step.value)) ||
            !board.isValidPlacement(step.cell / Size, step.cell % Size, step.value))
            throw std::invalid_argument("Invalid logical placement.");
    }
    for (const auto &elimination : step.eliminations)
    {
        if (elimination.cell < 0 || elimination.cell >= CellCount ||
            elimination.value < 1 || elimination.value > Size)
            throw std::invalid_argument("Invalid candidate elimination.");
    }

    if (step.cell >= 0)
    {
        int row = step.cell / Size;
        int column = step.cell % Size;
        board.setValue(row, column, step.value);
        candidates[step.cell] = 0;

        CandidateMask digit = digitBit(step.value);
        for (int cell = 0; cell < CellCount; ++cell)
        {
            int otherRow = cell / Size;
            int otherColumn = cell % Size;
            bool sameBox = otherRow / BoxSize == row / BoxSize && otherColumn / BoxSize == column / BoxSize;
            if (otherRow == row || otherColumn == column || sameBox)
            {
                candidates[cell] &= ~digit;
            }
        }
    }

    for (const auto &elimination : step.eliminations)
    {
        candidates[elimination.cell] &= ~digitBit(elimination.value);
    }
}

LogicalAnalysis LogicalSolver::analyze(const SudokuBoard &input, const std::function<void()> &checkpoint)
{
    SudokuBoard board = input;
    auto remainingCandidates = candidates(board);
    LogicalAnalysis result;
    while (!board.isComplete())
    {
        if (checkpoint)
        {
            checkpoint();
        }
        for (int cell = 0; cell < CellCount; ++cell)
        {
            int row = cell / Size;
            int column = cell % Size;
            int value = board.getValue(row, column);
            bool contradiction = value == 0
                                     ? remainingCandidates[cell] == 0
                                     : !board.isValidPlacement(row, column, value);
            if (contradiction)
            {
                result.contradiction = true;
                return result;
            }
        }

        auto step = next(board, remainingCandidates);
        if (!step)
        {
            break;
        }
        result.hardest = std::max(result.hardest, step->technique);
        apply(board, remainingCandidates, *step);
        result.steps.push_back(std::move(*step));
    }
    result.solved = board.isComplete();
    return result;
}
