#include "GenerationTask.h"
#include <stdexcept>

GenerationTask::~GenerationTask() { cancel(); }
void GenerationTask::cancel()
{
    cancelled_.store(true);
    if (worker_.joinable())
        worker_.join();
    result_ = {};
}
void GenerationTask::start(Difficulty difficulty)
{
    cancel();
    cancelled_.store(false);
    std::promise<Game> promise;
    auto result = promise.get_future();
    worker_ = std::thread([this, difficulty, promise = std::move(promise)]() mutable
                          {
        try
        {
            auto checkpoint = [this] {
                if (cancelled_.load()) throw std::runtime_error("Generation cancelled.");
            };
            SudokuGenerator generator(checkpoint);
            auto puzzle = generator.generate(difficulty);
            checkpoint();
            promise.set_value(Game(puzzle, difficulty, checkpoint));
        }
        catch (...) { promise.set_exception(std::current_exception()); } });
    result_ = std::move(result);
}
bool GenerationTask::ready() const
{
    return result_.valid() && result_.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
}
std::optional<Game> GenerationTask::take()
{
    if (!ready())
        return std::nullopt;
    if (worker_.joinable())
        worker_.join();
    return result_.get();
}
