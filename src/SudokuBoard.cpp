#include "SudokuBoard.h"

#include <stdexcept>

SudokuBoard::SudokuBoard() = default;

SudokuBoard::SudokuBoard(const Grid &puzzle) : cells_(puzzle)
{
    for (int row = 0; row < Size; ++row)
    {
        for (int column = 0; column < Size; ++column)
        {
            int value = cells_[row][column];
            if (value < 0 || value > 9)
            {
                throw std::invalid_argument("Puzzle values must be between 0 and 9.");
            }
            if (value != 0 && !isValidPlacement(row, column, value))
            {
                throw std::invalid_argument("Puzzle contains conflicting clues.");
            }
            fixed_[row][column] = (value != 0);
        }
    }
}

bool SudokuBoard::isInside(int row, int column) const
{
    return row >= 0 && row < Size && column >= 0 && column < Size;
}

const SudokuBoard::Grid &SudokuBoard::getGrid() const
{
    return cells_;
}

int SudokuBoard::getValue(int row, int column) const
{
    if (!isInside(row, column))
    {
        throw std::out_of_range("Cell is outside the board.");
    }
    return cells_[row][column];
}

bool SudokuBoard::isFixed(int row, int column) const
{
    if (!isInside(row, column))
    {
        throw std::out_of_range("Cell is outside the board.");
    }
    return fixed_[row][column];
}

bool SudokuBoard::setValue(int row, int column, int value)
{
    if (!isInside(row, column) || value < 0 || value > 9)
    {
        return false;
    }
    if (fixed_[row][column])
    {
        return false;
    }
    cells_[row][column] = value;
    return true;
}

bool SudokuBoard::eraseValue(int row, int column)
{
    return setValue(row, column, 0);
}

bool SudokuBoard::isValidPlacement(int row, int column, int value) const
{
    if (!isInside(row, column) || value < 1 || value > 9)
    {
        return false;
    }

    for (int index = 0; index < Size; ++index)
    {
        if (index != column && cells_[row][index] == value)
        {
            return false;
        }
        if (index != row && cells_[index][column] == value)
        {
            return false;
        }
    }

    int startRow = (row / 3) * 3;
    int startColumn = (column / 3) * 3;
    for (int r = startRow; r < startRow + 3; ++r)
    {
        for (int c = startColumn; c < startColumn + 3; ++c)
        {
            if ((r != row || c != column) && cells_[r][c] == value)
            {
                return false;
            }
        }
    }
    return true;
}

bool SudokuBoard::isComplete() const
{
    for (int row = 0; row < Size; ++row)
    {
        for (int column = 0; column < Size; ++column)
        {
            if (!isValidPlacement(row, column, cells_[row][column]))
            {
                return false;
            }
        }
    }
    return true;
}
