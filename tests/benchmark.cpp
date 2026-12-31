// Compares checking every ball for collisions against using the grid, and against a World.
// The world also uses the grid, but it solves the collisions a few times per step

#include "simulation.hpp"

#include <objects/verlet/world.hpp>
#include <utils/time.h>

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

// Same as above, but with a world. It gets the balls from a simulation, so that the piles
// are the same
static double time_world_steps(int ball_count, int steps)
{
    Simulation simulation(ball_count);
    World world(simulation.size, simulation.size);

    for (VerletBall *ball : simulation.balls)
    {
        world.add_ball(ball->current_position, ball->radius);
    }

    auto apply_circle = [&](VerletBall *ball)
    {
        simulation.circle.apply(ball);
    };

    for (int i = 0; i < SETTLE_STEPS; i++)
    {
        world.step(Simulation::TIME_STEP, apply_circle);
    }

    double start = Time::now();

    for (int i = 0; i < steps; i++)
    {
        world.step(Simulation::TIME_STEP, apply_circle);
    }

    double seconds = Time::now() - start;

    return seconds * 1000.0 / steps;
}

int main()
{
    printf("%8s %14s %14s %14s\n", "balls", "every ball", "grid", "world");

    for (int ball_count : {100, 400, 1000, 2000, 5000})
    {
        double slow = time_steps(ball_count, false, SLOW_STEPS);
        double fast = time_steps(ball_count, true, GRID_STEPS);
        double world = time_world_steps(ball_count, GRID_STEPS);
        printf("%8d %11.3f ms %11.3f ms %11.3f ms\n", ball_count, slow, fast, world);
    }

    return 0;
}
