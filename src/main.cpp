#include "UIManager.h"

#include <filesystem>
#include <iostream>
#include <stdexcept>

int main(int argc, char *argv[])
{
    try
    {
        std::filesystem::path executable = argc > 0 ? std::filesystem::absolute(argv[0]).parent_path()
                                                    : std::filesystem::current_path();
        auto fontPath = executable / "assets/fonts/NotoSans-Regular.ttf";
        if (!std::filesystem::exists(fontPath))
            fontPath = std::filesystem::path(SUDOKU_ASSET_DIR) / "fonts/NotoSans-Regular.ttf";
        if (!std::filesystem::exists(fontPath))
            throw std::runtime_error("Missing assets/fonts/NotoSans-Regular.ttf. Rebuild or copy assets beside the executable.");
        auto dataDirectory = executable;
        if (executable.filename() == "MacOS" && executable.parent_path().filename() == "Contents")
            dataDirectory = executable.parent_path().parent_path().parent_path();
        UIManager ui(fontPath, dataDirectory / "data/high_scores.txt");
        ui.run();
    }
    catch (const std::exception &error)
    {
        std::cerr << "Could not start Sudoku: " << error.what() << '\n';
        return 1;
    }
}
