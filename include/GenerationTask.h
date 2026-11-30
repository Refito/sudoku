#pragma once
#include "Game.h"
#include <atomic>
#include <future>
#include <optional>
#include <thread>

class GenerationTask
{
public:
    ~GenerationTask();
    void start(Difficulty difficulty);
    void cancel();
    bool ready() const;
    std::optional<Game> take();

private:
    std::atomic<bool> cancelled_{false};
    std::thread worker_;
    std::future<Game> result_;
};
