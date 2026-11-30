#pragma once

#include <array>

class SudokuBoard
{
public:
    static constexpr int Size = 9;
    using Grid = std::array<std::array<int, Size>, Size>;

    SudokuBoard();
    explicit SudokuBoard(const Grid &puzzle);

    int getValue(int row, int column) const;
    const Grid &getGrid() const;
    bool isFixed(int row, int column) const;
    bool setValue(int row, int column, int value);
    bool eraseValue(int row, int column);
    bool isValidPlacement(int row, int column, int value) const;
    bool isComplete() const;

private:
    Grid cells_{};
    std::array<std::array<bool, Size>, Size> fixed_{};

    bool isInside(int row, int column) const;
};
