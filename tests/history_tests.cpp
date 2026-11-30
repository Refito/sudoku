#include "TestSupport.h"
#include "Game.h"
#include <iostream>
#include <stdexcept>
#include <cstdlib>
#include <new>

namespace
{
    thread_local int allocationsUntilFailure = -1;
}

void *operator new(std::size_t bytes)
{
    if (allocationsUntilFailure == 0)
    {
        allocationsUntilFailure = -1;
        throw std::bad_alloc();
    }
    if (allocationsUntilFailure > 0)
        --allocationsUntilFailure;
    if (void *memory = std::malloc(bytes == 0 ? 1 : bytes))
        return memory;
    throw std::bad_alloc();
}

void operator delete(void *memory) noexcept { std::free(memory); }
void operator delete(void *memory, std::size_t) noexcept { std::free(memory); }

void checkHintAllocationFailures(const Game &original)
{
    for (int allocation = 0;; ++allocation)
    {
        Game attempt = original;
        allocationsUntilFailure = allocation;
        try
        {
            const auto result = attempt.hint();
            allocationsUntilFailure = -1;
            require(result == GameResult::Success && allocation > 0, "Hint allocation test did not run.");
            return;
        }
        catch (const std::bad_alloc &)
        {
            allocationsUntilFailure = -1;
            require(attempt.getBoard().getGrid() == original.getBoard().getGrid() &&
                        attempt.getNotes() == original.getNotes() &&
                        attempt.getCandidates() == original.getCandidates() &&
                        !attempt.getLastHint(),
                    "Failed hint changed the puzzle.");
            require(attempt.getHintsLeft() == original.getHintsLeft() &&
                        attempt.getSelectedRow() == original.getSelectedRow() &&
                        attempt.getSelectedColumn() == original.getSelectedColumn(),
                    "Failed hint changed the allowance or selection.");
            require(attempt.historySize() == original.historySize() &&
                        attempt.canRedo() == original.canRedo(),
                    "Failed hint changed history.");
            if (original.canRedo())
            {
                Game expected = original;
                expected.redo();
                require(attempt.redo() == GameResult::Success &&
                            attempt.getNotes() == expected.getNotes(),
                        "Failed hint replaced the redo branch.");
            }
        }
    }
}

int main()
{
    try
    {
        SudokuGenerator generator(16);
        auto puzzle = generator.generate(Difficulty::Easy);
        Game game(puzzle, Difficulty::Easy);
        require(!game.canUndo() && !game.canRedo() && !game.beginReplay(), "Fresh history not empty.");
        checkHintAllocationFailures(game);
        auto initial = game.getBoard().getGrid();
        require(game.beginLogicalReplay(), "Solver trace unavailable.");
        require(game.replayLength() == game.getAnalysis().steps.size(), "Wrong solver trace length.");
        while (game.stepReplay(1))
        {
        }
        require(game.getBoard().getGrid() == puzzle.solution && !game.isWon(), "Solver trace changed completion state.");
        require(game.getHintsLeft() == 3 && game.historySize() == 0, "Solver trace consumed hints/history.");
        game.endReplay();
        require(game.getBoard().getGrid() == initial, "Solver trace changed live board.");
        int cell = 0;
        while (puzzle.puzzle[cell / 9][cell % 9])
            ++cell;
        game.selectCell(cell / 9, cell % 9);
        require(game.toggleNote(0) == GameResult::InvalidValue, "Invalid note accepted.");
        require(game.toggleNote(3) == GameResult::Success, "Note failed.");
        require(game.getNotes()[cell] == (1 << 3), "Wrong note.");
        game.undo();
        checkHintAllocationFailures(game);
        game.redo();
        game.enterValue(4);
        require(game.getNotes()[cell] == 0, "Placement retained cell notes.");
        require(game.undo() == GameResult::Success && game.getNotes()[cell] == (1 << 3) &&
                    game.getBoard().getValue(cell / 9, cell % 9) == 0,
                "Undo did not restore notes.");
        require(game.redo() == GameResult::Success && game.getBoard().getValue(cell / 9, cell % 9) == 4, "Redo failed.");
        game.undo();
        game.toggleNote(7);
        require(!game.canRedo(), "New action retained redo branch.");
        auto notes = game.getNotes();
        auto grid = game.getBoard().getGrid();
        require(game.beginReplay(), "Replay did not start.");
        require(game.getNotes()[cell] == 0 && game.replayPosition() == 0, "Replay did not start at initial state.");
        require(game.enterValue(9) == GameResult::Replaying && game.undo() == GameResult::Replaying &&
                    game.submit() == GameResult::Replaying,
                "Replay allowed mutation.");
        require(!game.stepReplay(-1), "Replay moved before start.");
        while (game.stepReplay(1))
        {
        }
        require(game.replayPosition() == game.historySize() && game.getNotes() == notes &&
                    game.getBoard().getGrid() == grid,
                "Replay did not reproduce current branch.");
        require(!game.stepReplay(2), "Invalid replay direction accepted.");
        game.stepReplay(-1);
        game.endReplay();
        require(game.getNotes() == notes && game.getBoard().getGrid() == grid, "Replay changed live state.");
        game.erase();
        require(game.getNotes()[cell] == 0, "Erase retained notes.");
        game.undo();
        require(game.getNotes() == notes, "Erase undo lost notes.");
        game.enterValue(puzzle.solution[cell / 9][cell % 9]);
        game.check();
        game.undo();
        require(game.getChecksLeft() == 2, "Undo refunded check quota.");
        for (int r = 0; r < 9; ++r)
            for (int c = 0; c < 9; ++c)
                if (!game.getBoard().isFixed(r, c))
                {
                    game.selectCell(r, c);
                    game.enterValue(puzzle.solution[r][c]);
                }
        require(game.submit() == GameResult::Won, "Completion failed.");
        require(!game.canUndo() && game.beginReplay(), "Completed replay unavailable.");
        while (game.stepReplay(1))
        {
        }
        require(game.getBoard().getGrid() == puzzle.solution, "Completed replay mismatch.");
        game.endReplay();
        require(game.isWon() && game.submit() == GameResult::Finished, "Replay altered completion state.");
        game.newGame(Difficulty::Easy);
        require(game.historySize() == 0 && !game.isReplaying(), "New game retained history.");
        std::cout << "History, notes and replay tests passed.\n";
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
