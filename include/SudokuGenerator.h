#pragma once

#include "LogicalSolver.h"

#include <random>

enum class Difficulty
{
    Easy,
    Medium,
    Hard,
    Expert
};

struct GeneratedPuzzle
{
    SudokuBoard::Grid puzzle{};
    SudokuBoard::Grid solution{};
};

class SudokuGenerator
{
public:
    SudokuGenerator();
    explicit SudokuGenerator(std::function<void()> checkpoint);
    explicit SudokuGenerator(unsigned int seed);

    bool solve(SudokuBoard &board);
    int countSolutions(const SudokuBoard &board, int limit = 2) const;
    GeneratedPuzzle generate(Difficulty difficulty);
    static void validateDifficulty(Difficulty difficulty);
    static Difficulty rate(const LogicalAnalysis &analysis);

private:
    std::mt19937 random_;
    std::function<void()> checkpoint_;
    void checkpoint() const;

    bool hasValidEntries(const SudokuBoard &board) const;
    bool findEmptyCell(const SudokuBoard &board, int &row, int &column) const;
    enum class DigitOrder
    {
        Ascending,
        Shuffled
    };
    bool fillBoard(SudokuBoard &board, DigitOrder order);
    int countRecursive(SudokuBoard &board, int limit) const;
};
