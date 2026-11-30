#pragma once

#include "SudokuBoard.h"
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

enum class Technique
{
    NakedSingle,
    HiddenSingle,
    NakedPair,
    XWing
};
using CandidateMask = std::uint16_t;
using CandidateGrid = std::array<CandidateMask, SudokuBoard::Size * SudokuBoard::Size>;
struct Elimination
{
    int cell = -1;
    int value = 0;
};
struct LogicalStep
{
    Technique technique = Technique::NakedSingle;
    std::vector<int> cells;
    int cell = -1;
    int value = 0;
    std::vector<Elimination> eliminations;
    CandidateMask digits = 0;
};
struct LogicalAnalysis
{
    bool solved = false;
    bool contradiction = false;
    Technique hardest = Technique::NakedSingle;
    std::vector<LogicalStep> steps;
};

namespace LogicalSolver
{
    CandidateGrid candidates(const SudokuBoard &board);
    std::optional<LogicalStep> next(const SudokuBoard &board, const CandidateGrid &candidates);
    void apply(SudokuBoard &board, CandidateGrid &candidates, const LogicalStep &step);
    LogicalAnalysis analyze(const SudokuBoard &board, const std::function<void()> &checkpoint = {});
}
