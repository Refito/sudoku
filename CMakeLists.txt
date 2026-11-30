cmake_minimum_required(VERSION 3.16)
project(Sudoku LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(Threads REQUIRED)
add_library(sudoku_logic src/LogicalSolver.cpp src/GenerationTask.cpp src/SudokuBoard.cpp src/SudokuGenerator.cpp src/Game.cpp src/Localization.cpp src/ScoreManager.cpp)
target_include_directories(sudoku_logic PUBLIC include)
target_link_libraries(sudoku_logic PUBLIC Threads::Threads)

option(SUDOKU_BUILD_GUI "Build the SFML graphical game" ON)
if(SUDOKU_BUILD_GUI)
    find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System)
    add_executable(sudoku src/main.cpp src/UIManager.cpp src/Button.cpp)
    target_link_libraries(sudoku PRIVATE sudoku_logic SFML::Graphics)
    target_compile_definitions(sudoku PRIVATE SUDOKU_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_custom_command(TARGET sudoku POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:sudoku>/assets")
    if(APPLE)
        set(SUDOKU_APP_DIR "${CMAKE_CURRENT_BINARY_DIR}/Sudoku.app/Contents")
        add_custom_command(TARGET sudoku POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "${SUDOKU_APP_DIR}/MacOS"
            COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:sudoku>" "${SUDOKU_APP_DIR}/MacOS/sudoku"
            COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/packaging/Info.plist" "${SUDOKU_APP_DIR}/Info.plist"
            COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets" "${SUDOKU_APP_DIR}/MacOS/assets")
    endif()
endif()

enable_testing()
add_executable(board_tests tests/board_tests.cpp)
target_link_libraries(board_tests PRIVATE sudoku_logic)
add_test(NAME board_tests COMMAND board_tests)

add_executable(generator_tests tests/generator_tests.cpp)
target_link_libraries(generator_tests PRIVATE sudoku_logic)
add_test(NAME generator_tests COMMAND generator_tests)

add_executable(game_tests tests/game_tests.cpp)
target_link_libraries(game_tests PRIVATE sudoku_logic)
add_test(NAME game_tests COMMAND game_tests)

add_executable(localization_tests tests/localization_tests.cpp)
target_link_libraries(localization_tests PRIVATE sudoku_logic)
add_test(NAME localization_tests COMMAND localization_tests)

add_executable(score_tests tests/score_tests.cpp)
target_link_libraries(score_tests PRIVATE sudoku_logic)
add_test(NAME score_tests COMMAND score_tests)

foreach(test_name logical history generation_task)
    add_executable(${test_name}_tests tests/${test_name}_tests.cpp)
    target_link_libraries(${test_name}_tests PRIVATE sudoku_logic)
    add_test(NAME ${test_name}_tests COMMAND ${test_name}_tests)
endforeach()
