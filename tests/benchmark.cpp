// Compares checking every ball for collisions against using the grid

#include "simulation.hpp"

#include <cstdio>

static const int SETTLE_STEPS = 300;
static const int SLOW_STEPS = 30;
static const int GRID_STEPS = 300;

static void run_steps(Simulation *simulation, bool use_grid, int steps)
{
    for (int i = 0; i < steps; i++)
    {
        simulation->step(use_grid);
    }
}

// Get the average time that a step takes, in milliseconds
static double time_steps(int ball_count, bool use_grid, int steps)
{
    // Let the pile form first
    Simulation simulation(ball_count);
    run_steps(&simulation, true, SETTLE_STEPS);

    double start = Time::now();
    run_steps(&simulation, use_grid, steps);
    double seconds = Time::now() - start;

    return seconds * 1000.0 / steps;
}

int main()
{
    printf("%8s %14s %14s %9s\n", "balls", "every ball", "grid", "speedup");

    for (int ball_count : {100, 400, 1000, 2000, 5000})
    {
        double slow = time_steps(ball_count, false, SLOW_STEPS);
        double fast = time_steps(ball_count, true, GRID_STEPS);
        printf("%8d %11.3f ms %11.3f ms %8.1fx\n", ball_count, slow, fast, slow / fast);
    }

    return 0;
}
