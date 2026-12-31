// Compares checking every ball for collisions against using the grid

#include "simulation.hpp"

#include <cstdio>

static double time_steps(int ball_count, bool use_grid, int steps)
{
    // Let the pile form first
    Simulation simulation(ball_count);

    for (int i = 0; i < 300; i++)
    {
        simulation.step(true);
    }

    double start = Time::now();

    for (int i = 0; i < steps; i++)
    {
        simulation.step(use_grid);
    }

    return (Time::now() - start) * 1000.0 / steps;
}

int main()
{
    printf("%8s %14s %14s %9s\n", "balls", "every ball", "grid", "speedup");

    for (int ball_count : {100, 400, 1000, 2000, 5000})
    {
        double slow = time_steps(ball_count, false, 30);
        double fast = time_steps(ball_count, true, 300);
        printf("%8d %11.3f ms %11.3f ms %8.1fx\n", ball_count, slow, fast, slow / fast);
    }

    return 0;
}
