#include "TestSupport.h"
#include "GenerationTask.h"
#include <iostream>
#include <stdexcept>
void waitForResult(const GenerationTask &task)
{
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (!task.ready() && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    require(task.ready(), "Background generation timed out.");
}

int main()
{
    try
    {
        SudokuGenerator cancelled([] { throw std::runtime_error("cancelled"); });
        bool stopped = false;
        try { cancelled.generate(Difficulty::Expert); } catch (const std::runtime_error &) { stopped = true; }
        require(stopped, "Generator ignored cancellation callback.");
        GenerationTask task;
        require(!task.ready() && !task.take(), "Idle task has result.");
        task.start(Difficulty::Expert);
        task.start(Difficulty::Easy); // Supersede pending work.
        waitForResult(task);
        auto game = task.take();
        require(game && game->getDifficulty() == Difficulty::Easy, "Stale task replaced latest request.");
        require(!task.ready() && !task.take(), "Result consumed twice.");
        task.start(Difficulty::Hard);
        task.cancel();
        require(!task.ready() && !task.take(), "Cancelled result remained available.");
        task.cancel();
        task.start(static_cast<Difficulty>(99));
        waitForResult(task);
        bool failed = false;
        try { task.take(); } catch (const std::invalid_argument &) { failed = true; }
        require(failed, "Worker exception not propagated.");
        { GenerationTask closing; closing.start(Difficulty::Expert); }
        std::cout << "Background cancellation, replacement and failure tests passed.\n";
    }
    catch (const std::exception &e) { std::cerr << e.what() << '\n'; return 1; }
}
