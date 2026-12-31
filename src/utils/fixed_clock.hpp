#ifndef FIXED_CLOCK_HPP
#define FIXED_CLOCK_HPP

#include <algorithm>

// Splits the time of every frame into steps that always take the same time, so that the
// physics is the same at any frame rate
class FixedClock
{
public:
    // Seconds
    static constexpr double TIME_STEP = 1.0 / 120.0;

    // Go into slow motion after this. Otherwise a slow computer would have to do more
    // steps every frame, which makes the frames even slower
    static constexpr double MAX_FRAME_TIME = 0.05;

    // Add the time that a frame took. Returns how many steps have to be done for it
    int advance(double elapsed)
    {
        this->remaining += std::min(elapsed, MAX_FRAME_TIME);

        int steps = this->remaining / TIME_STEP;
        this->remaining -= steps * TIME_STEP;

        return steps;
    }

    // Get how far the time is in between the last two steps, from 0 to 1. Drawing the
    // objects in between their last two positions makes them move smoothly
    float get_progress() const
    {
        return this->remaining / TIME_STEP;
    }

private:
    double remaining = 0.0;
};

#endif // FIXED_CLOCK_HPP
