#include "TestSupport.h"
#include "SudokuBoard.h"

#include <iostream>
#include <stdexcept>

int main()
{
    try
    {
        SudokuBoard::Grid puzzle{};
        puzzle[0][0] = 5;
        SudokuBoard board(puzzle);

        require(board.isFixed(0, 0), "Clues must be fixed.");
        require(!board.setValue(0, 0, 2), "Cannot overwrite a clue.");
        require(!board.eraseValue(0, 0), "Cannot erase a clue.");
        require(board.getValue(0, 0) == 5, "Clue must stay unchanged.");
        require(!board.isValidPlacement(0, 8, 5), "Row conflict missed.");
        require(!board.isValidPlacement(8, 0, 5), "Column conflict missed.");
        require(!board.isValidPlacement(1, 1, 5), "Box conflict missed.");
        require(board.isValidPlacement(4, 4, 5), "Legal move rejected.");
        require(board.isValidPlacement(0, 0, 5), "Cell must not conflict with itself.");
        require(board.setValue(0, 1, 5), "Player may enter an incorrect value.");
        require(!board.isValidPlacement(0, 1, 5), "Incorrect entry must be detectable.");
        require(board.eraseValue(0, 1), "Player entry must be erasable.");
        require(board.getValue(0, 1) == 0, "Erase must clear the cell.");
        require(!board.isComplete(), "Incomplete board accepted.");
        require(!board.setValue(-1, 0, 2), "Invalid row accepted.");
        require(!board.setValue(0, 9, 2), "Invalid column accepted.");
        require(!board.setValue(0, 1, 10), "Invalid value accepted.");
        require(!board.isValidPlacement(0, 1, 0), "Zero is not a placement.");

        SudokuBoard completed;
        for (int row = 0; row < 9; ++row)
        {
            for (int column = 0; column < 9; ++column)
            {
                completed.setValue(row, column, (row * 3 + row / 3 + column) % 9 + 1);
            }
        }
        require(completed.isComplete(), "Valid completed board rejected.");
        completed.setValue(0, 0, 2);
        require(!completed.isComplete(), "Full board with duplicates accepted.");

        bool rejected = false;
        try
        {
            puzzle[0][1] = 5;
            SudokuBoard invalid(puzzle);
        }
        catch (const std::invalid_argument &)
        {
            rejected = true;
        }
        require(rejected, "Conflicting initial clues accepted.");

        rejected = false;
        try
        {
            board.getValue(9, 0);
        }
        catch (const std::out_of_range &)
        {
            rejected = true;
        }
        require(rejected, "Invalid read must throw.");
        std::cout << "All board tests passed.\n";
    }
    catch (const std::exception &error)
    {
        std::cerr << "Test failed: " << error.what() << '\n';
        return 1;
    }
}
