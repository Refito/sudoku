#include "TestSupport.h"
#include "Game.h"

#include <iostream>
#include <stdexcept>

int main()
{
    try
    {
        SudokuGenerator generator(16);
        auto generated = generator.generate(Difficulty::Easy);
        Game game(generated, Difficulty::Easy);
        require(game.getChecksLeft() == 3 && game.getHintsLeft() == 3, "Wrong initial limits.");
        require(game.getSelectedRow() == -1 && game.getSelectedColumn() == -1, "Unexpected selection.");
        require(game.enterValue(1) == GameResult::NoSelection, "Entry needs selection.");
        require(game.erase() == GameResult::NoSelection, "Erase needs selection.");
        require(game.check() == GameResult::NoSelection, "Check needs selection.");

        require(game.submit() == GameResult::Incomplete && !game.isWon(), "Empty cells accepted.");

        int emptyRow = -1;
        int emptyColumn = -1;
        for (int row = 0; row < 9; ++row)
        {
            for (int column = 0; column < 9; ++column)
            {
                game.selectCell(row, column);
                if (generated.puzzle[row][column] != 0)
                {
                    require(game.enterValue(1) == GameResult::FixedCell, "Clue editable.");
                    require(game.erase() == GameResult::FixedCell, "Clue erasable.");
                    require(game.check() == GameResult::FixedCell, "Clue check consumed.");

                }
                else
                {
                    emptyRow = row;
                    emptyColumn = column;
                }
            }
        }
        require(game.getChecksLeft() == 3 && game.getHintsLeft() == 3, "Invalid actions consumed attempts.");
        game.selectCell(emptyRow, emptyColumn);
        require(!game.selectCell(9, 0) && !game.selectCell(0, -1), "Invalid coordinates accepted.");
        require(game.getSelectedRow() == emptyRow && game.getSelectedColumn() == emptyColumn, "Invalid selection changed state.");
        require(game.check() == GameResult::EmptyCell && game.getChecksLeft() == 3, "Empty check consumed attempt.");
        require(game.enterValue(0) == GameResult::InvalidValue, "Zero entry accepted.");
        require(game.enterValue(10) == GameResult::InvalidValue, "Out of range entry accepted.");
        int answer = generated.solution[emptyRow][emptyColumn];
        game.enterValue(answer % 9 + 1);
        require(game.check() == GameResult::Incorrect && game.getChecksLeft() == 2, "Wrong entry not detected.");
        require(game.hint() == GameResult::Incorrect && game.getHintsLeft() == 3,
                "Logical hints must reject wrong entries without spending attempts.");
        game.enterValue(answer);
        require(game.check() == GameResult::Correct && game.getChecksLeft() == 1, "Correct check failed.");
        require(game.check() == GameResult::Correct && game.getChecksLeft() == 0, "Last check failed.");
        require(game.check() == GameResult::NoAttempts, "Check limit ignored.");
        for (int i = 0; i < 3; ++i)
        {
            require(game.hint() == GameResult::Success, "Logical hint failed.");
            require(game.getLastHint().has_value(), "Hint lacks explanation.");
            require(game.undo() == GameResult::Success, "Hint cannot be undone.");
            require(game.getHintsLeft() == 2 - i, "Undo refunded hint quota.");
            require(game.redo() == GameResult::Success, "Hint cannot be redone.");
        }
        require(game.hint() == GameResult::NoAttempts, "Hint limit ignored.");

        for (int row = 0; row < 9; ++row)
        {
            for (int column = 0; column < 9; ++column)
            {
                if (!game.getBoard().isFixed(row, column))
                {
                    game.selectCell(row, column);
                    game.enterValue(generated.solution[row][column]);
                }
            }
        }
        game.selectCell(emptyRow, emptyColumn);
        game.enterValue(answer % 9 + 1);
        require(game.submit() == GameResult::Incorrect && !game.isWon(), "Invalid full board accepted.");
        game.enterValue(answer);
        require(!game.isWon(), "Victory must require Submit.");
        require(game.submit() == GameResult::Won && game.isWon(), "Valid board not accepted.");
        auto finalTime = game.getElapsedSeconds();
        require(finalTime >= 0, "Negative time.");
        require(!game.selectCell(0, 0), "Selection changed after victory.");
        require(game.enterValue(1) == GameResult::Finished, "Entry allowed after victory.");
        require(game.erase() == GameResult::Finished, "Erase allowed after victory.");
        require(game.check() == GameResult::Finished, "Check allowed after victory.");
        require(game.hint() == GameResult::Finished, "Hint allowed after victory.");
        require(game.submit() == GameResult::Finished, "Repeated victory allowed.");
        require(game.getElapsedSeconds() == finalTime, "Final time changed.");

        game.newGame(Difficulty::Medium);
        require(game.getDifficulty() == Difficulty::Medium && !game.isWon(), "Restart did not reset state.");
        require(game.getSelectedRow() == -1 && game.getSelectedColumn() == -1, "Restart kept selection.");
        require(game.getChecksLeft() == 3 && game.getHintsLeft() == 3, "Restart kept used limits.");
        require(game.submit() == GameResult::Incomplete, "Restart kept old board.");

        bool rejected = false;
        auto invalid = generated;
        invalid.solution[0][0] = 0;
        try
        {
            Game bad(invalid, Difficulty::Easy);
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        require(rejected, "Incomplete solution accepted.");
        rejected = false;
        invalid.puzzle = {};
        invalid.solution = generated.solution;
        try
        {
            Game bad(invalid, Difficulty::Easy);
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        require(rejected, "Non-unique game accepted.");

        std::cout << "All game tests passed.\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << "Test failed: " << error.what() << '\n';
        return 1;
    }
}
