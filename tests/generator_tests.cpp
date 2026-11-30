#include "TestSupport.h"
#include "SudokuGenerator.h"

#include <array>
#include <iostream>
#include <utility>
#include <stdexcept>

int main()
{
    try
    {
        SudokuBoard::Grid puzzle{{{{5, 3, 0, 0, 7, 0, 0, 0, 0}},
                                  {{6, 0, 0, 1, 9, 5, 0, 0, 0}},
                                  {{0, 9, 8, 0, 0, 0, 0, 6, 0}},
                                  {{8, 0, 0, 0, 6, 0, 0, 0, 3}},
                                  {{4, 0, 0, 8, 0, 3, 0, 0, 1}},
                                  {{7, 0, 0, 0, 2, 0, 0, 0, 6}},
                                  {{0, 6, 0, 0, 0, 0, 2, 8, 0}},
                                  {{0, 0, 0, 4, 1, 9, 0, 0, 5}},
                                  {{0, 0, 0, 0, 8, 0, 0, 7, 9}}}};
        SudokuGenerator generator(16);
        SudokuBoard board(puzzle);
        require(generator.countSolutions(board) == 1, "Known puzzle must be unique.");
        require(board.getGrid() == puzzle, "Counting must not modify the input.");
        require(generator.solve(board), "Known puzzle must be solvable.");
        require(board.isComplete(), "Solver returned an invalid solution.");
        require(board.getValue(0, 2) == 4, "Unexpected solution.");
        require(board.isFixed(0, 0) && !board.isFixed(0, 2), "Solver changed fixed flags.");
        require(generator.countSolutions(board) == 1, "Completed valid board has one solution.");
        for (int row = 0; row < 9; ++row)
        {
            for (int column = 0; column < 9; ++column)
            {
                if (puzzle[row][column] != 0)
                {
                    require(board.getValue(row, column) == puzzle[row][column], "Solver changed a clue.");
                }
            }
        }

        SudokuBoard impossible(puzzle);
        require(impossible.isValidPlacement(0, 2, 1), "Expected locally legal move.");
        impossible.setValue(0, 2, 1);
        auto before = impossible.getGrid();
        require(generator.countSolutions(impossible) == 0, "Impossible board has solutions.");
        require(!generator.solve(impossible), "Impossible board solved.");
        require(impossible.getGrid() == before, "Failed solve must preserve input.");

        SudokuBoard invalid(puzzle);
        invalid.setValue(0, 2, 5);
        require(generator.countSolutions(invalid) == 0, "Conflicting entries accepted.");
        require(!generator.solve(invalid), "Conflicting entries solved.");

        SudokuBoard empty;
        require(generator.countSolutions(empty) == 2, "Multiple solutions must stop at two.");
        require(generator.countSolutions(empty, 1) == 1, "Custom limit ignored.");
        require(empty.getValue(0, 0) == 0, "Counting changed empty board.");
        bool rejected = false;
        try
        {
            generator.countSolutions(empty, 0);
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        require(rejected, "Invalid solution limit accepted.");

        LogicalAnalysis rating;
        require(SudokuGenerator::rate(rating) == Difficulty::Expert, "A stalled analysis must be Expert.");
        rating.solved = true;
        for (const auto &[technique, expected] : std::array{
                 std::pair{Technique::NakedSingle, Difficulty::Easy},
                 std::pair{Technique::HiddenSingle, Difficulty::Medium},
                 std::pair{Technique::NakedPair, Difficulty::Hard},
                 std::pair{Technique::XWing, Difficulty::Expert}})
        {
            rating.hardest = technique;
            require(SudokuGenerator::rate(rating) == expected, "Technique mapped to the wrong difficulty.");
        }

        const Difficulty levels[]{Difficulty::Easy, Difficulty::Medium,
                                  Difficulty::Hard, Difficulty::Expert};
        for (unsigned int seed : {16u, 42u, 2026u})
        {
            SudokuGenerator seeded(seed);
            for (Difficulty level : levels)
            {
                auto generated = seeded.generate(level);
                SudokuBoard game(generated.puzzle);
                SudokuBoard solution(generated.solution);
                require(solution.isComplete(), "Generated solution invalid.");
                require(seeded.countSolutions(game) == 1, "Generated puzzle not unique.");
                int clues = 0;
                for (int row = 0; row < 9; ++row)
                {
                    for (int column = 0; column < 9; ++column)
                    {
                        int value = game.getValue(row, column);
                        require(game.isFixed(row, column) == (value != 0), "Wrong fixed flag.");
                        if (value != 0)
                        {
                            ++clues;
                            require(value == solution.getValue(row, column), "Clue differs from solution.");
                        }
                    }
                }
                require(clues > 0 && clues <= 50, "Unexpected clue range.");
                auto analysis = LogicalSolver::analyze(SudokuBoard(generated.puzzle));
                require(SudokuGenerator::rate(analysis) == level, "Wrong logical difficulty.");
                require(seeded.solve(game), "Generated puzzle unsolvable.");
                require(game.getGrid() == generated.solution, "Stored solution differs from solved puzzle.");
            }
        }
        SudokuGenerator first(123);
        SudokuGenerator second(123);
        require(first.generate(Difficulty::Easy).puzzle == second.generate(Difficulty::Easy).puzzle,
                "Same seed must reproduce a puzzle in this environment.");
        std::cout << "All generator tests passed (12 puzzles across four levels).\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << "Test failed: " << error.what() << '\n';
        return 1;
    }
}
