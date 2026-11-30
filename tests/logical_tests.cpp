#include "TestSupport.h"
#include "SudokuGenerator.h"
#include "Localization.h"
#include <iostream>
#include <stdexcept>
int main()
{
    try
    {
        SudokuBoard empty;
        auto full = LogicalSolver::candidates(empty);
        auto c = full;
        c[0] = 1 << 4;
        auto step = LogicalSolver::next(empty, c);
        require(step && step->technique == Technique::NakedSingle && step->value == 4, "Missing naked single.");
        c = full;
        for (int col = 0; col < 9; ++col)
            if (col != 3)
                c[col] &= ~(1 << 9);
        step = LogicalSolver::next(empty, c);
        require(step && step->technique == Technique::HiddenSingle && step->cell == 3 && step->value == 9,
                "Missing hidden single.");
        c = full;
        c[0] = c[1] = (1 << 1) | (1 << 2);
        step = LogicalSolver::next(empty, c);
        require(step && step->technique == Technique::NakedPair && step->eliminations.size() == 14,
                "Missing pair eliminations.");
        auto before = c;
        LogicalSolver::apply(empty, c, *step);
        require(c[0] == before[0] && !(c[2] & (1 << 1)) && c[9] == before[9], "Pair removed wrong candidates.");
        require(empty.getValue(0, 0) == 0, "Elimination placed a value.");
        for (int transpose = 0; transpose < 2; ++transpose)
        {
            c = full;
            auto cell = [transpose](int r, int col)
            { return transpose ? col * 9 + r : r * 9 + col; };
            for (int row : {0, 3})
                for (int col = 0; col < 9; ++col)
                    if (col != 1 && col != 7)
                        c[cell(row, col)] &= ~(1 << 5);
            step = LogicalSolver::next(empty, c);
            require(step && step->technique == Technique::XWing && step->cells.size() == 4 &&
                        step->eliminations.size() == 14,
                    "Missing row/column X-Wing.");
            LogicalSolver::apply(empty, c, *step);
            require(!(c[cell(1, 1)] & (1 << 5)) && (c[cell(0, 1)] & (1 << 5)) &&
                        (c[cell(1, 2)] & (1 << 5)),
                    "X-Wing removed wrong candidates.");
            Localization en, bg(Language::Bulgarian);
            require(en.explain(*step) != bg.explain(*step), "Explanation must be translated.");
        }
        require(!LogicalSolver::next(empty, full), "Empty board should have no logical move.");
        require(!LogicalSolver::analyze(empty).solved, "Empty board solved by guessing.");
        c = full;
        c[0] = 0;
        c[1] = 1 << 4;
        require(!LogicalSolver::next(empty, c), "Ignored candidate contradiction.");

        auto checkRejected = [&](const LogicalStep &move)
        {
            SudokuBoard board;
            auto masks = full;
            try
            {
                LogicalSolver::apply(board, masks, move);
            }
            catch (const std::invalid_argument &)
            {
                require(board.getGrid() == empty.getGrid() && masks == full,
                        "Rejected step changed solver state.");
                return;
            }
            throw std::runtime_error("Malformed step was accepted.");
        };
        checkRejected({Technique::NakedSingle, {}, 81, 1, {}});
        checkRejected({Technique::NakedSingle, {}, 0, 32, {}});
        checkRejected({Technique::NakedSingle, {}, 0, 1, {{1, 2}, {-1, 2}}});
        checkRejected({Technique::NakedPair, {}, -1, 0, {{2, 32}}});

        bool rejectedExplanation = false;
        try
        {
            Localization{}.explain({Technique::HiddenSingle, {}, 0, 1, {}});
        }
        catch (const std::invalid_argument &)
        {
            rejectedExplanation = true;
        }
        require(rejectedExplanation, "Explained a hidden single without a supporting unit.");

        // Validate every logical placement/elimination against an independent unique solution.
        SudokuGenerator generator(16);
        for (auto level : {Difficulty::Easy, Difficulty::Medium, Difficulty::Hard, Difficulty::Expert})
        {
            auto puzzle = generator.generate(level);
            SudokuBoard board(puzzle.puzzle);
            auto original = board.getGrid();
            auto analysis = LogicalSolver::analyze(board);
            require(board.getGrid() == original, "Analysis mutated input.");
            require(SudokuGenerator::rate(analysis) == level, "Incorrect rating.");
            c = LogicalSolver::candidates(board);
            for (const auto &move : analysis.steps)
            {
                if (move.cell >= 0)
                    require(move.value == puzzle.solution[move.cell / 9][move.cell % 9], "Unsound placement.");
                for (const auto &e : move.eliminations)
                    require(e.value != puzzle.solution[e.cell / 9][e.cell % 9], "Eliminated true solution.");
                LogicalSolver::apply(board, c, move);
            }
            require(analysis.solved == board.isComplete(), "Trace does not reproduce analysis.");
            if (analysis.solved)
                require(board.getGrid() == puzzle.solution, "Trace solution mismatch.");
        }
        SudokuBoard invalid;
        invalid.setValue(0, 0, 1);
        invalid.setValue(0, 1, 1);
        require(LogicalSolver::analyze(invalid).contradiction, "Conflict not detected.");
        std::cout << "Logical strategy and trace tests passed.\n";
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
