#ifndef TIME_H
#define TIME_H

#include <chrono>

class Time
{
public:
    // Get the current time in seconds. This is wall clock time: clock() counts
    // CPU time everywhere but Windows, which made the physics run slow there.
    static double now()
    {
        auto time = std::chrono::steady_clock::now().time_since_epoch();

        return std::chrono::duration<double>(time).count();
    }
};

#endif // TIME_H
