#pragma once
#include <chrono>

class Stopwatch
{
public:
    using clock = std::chrono::steady_clock;

    void Start()
    {
        if (!running)
        {
            startTime = clock::now();
            running = true;
        }
    }

    void Stop()
    {
        if (running)
        {
            elapsed += clock::now() - startTime;
            running = false;
        }
    }

    void Reset()
    {
        elapsed = clock::duration::zero();
        running = false;
    }

    void Restart()
    {
        Reset();
        Start();
    }

    bool IsRunning() const { return running; }

    double ElapsedMilliseconds() const
    {
        return std::chrono::duration<double, std::milli>(GetElapsed()).count();
    }

    double ElapsedSeconds() const
    {
        return std::chrono::duration<double>(GetElapsed()).count();
    }

private:
    clock::duration GetElapsed() const
    {
        return running ? elapsed + (clock::now() - startTime) : elapsed;
    }

    clock::time_point startTime{};
    clock::duration elapsed = clock::duration::zero();
    bool running = false;
};