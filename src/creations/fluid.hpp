#ifndef CREATIONS_VERLET_FLUID_HPP
#define CREATIONS_VERLET_FLUID_HPP

#include <objects/verlet/ball/colliders/circle.hpp>
#include <objects/verlet/ball/colliders/line.hpp>
#include <objects/verlet/ball/ball.hpp>
#include <objects/verlet/grid.hpp>
#include <testing/scene.hpp>

class FluidCreation
{
public:
    static void start()
    {
        CircleCollider circle = Scene::create_open_circle(CIRCLE_POSITION, CIRCLE_RADIUS, CIRCLE_THICKNESS);
        LineCollider line(LINE_POSITION, LINE_LENGTH, LINE_ANGLE, LINE_WIDTH);

        Scene scene;
        scene.add_balls_over_time(BALLS);

        // With the grid, only nearby balls are checked for collisions
        Grid<VerletBall> grid(WINDOW_WIDTH, WINDOW_HEIGHT, GRID_CELL_SIZE);

        auto update_ball = [&](VerletBall *ball)
        {
            ball->step_with_grid(&grid);
            line.apply(ball);
            circle.apply(ball);
        };

        auto draw_frame = [&]()
        {
            Utils::draw_background(&scene.window);
            Utils::spawn_verlet_balls(&scene.balls);

            circle.draw(&scene.window);
            line.draw(&scene.window);
            scene.update_balls(update_ball);
            Utils::draw_verlet_balls(&scene.window, &scene.balls);
        };

        scene.run(draw_frame);
    }

private:
    static inline const Vec2D<float> CIRCLE_POSITION = Vec2D<float>(400.0f, 300.0f);
    static constexpr float CIRCLE_RADIUS = 295.0f;
    static constexpr float CIRCLE_THICKNESS = 2.0f;

    static inline const Vec2D<float> LINE_POSITION = Vec2D<float>(200.0f, 250.0f);
    static constexpr float LINE_LENGTH = 150.0f;
    static constexpr float LINE_ANGLE = 60.0f;
    static constexpr int LINE_WIDTH = 2;

    static inline const BallSettings BALLS = {
        .count = 400,
        .radius = 4.0f,
        .position = Vec2D<float>(200.0f, 200.0f),
        .interval = 10,
        .random_color = false,
    };

    static constexpr int GRID_CELL_SIZE = 16; // Twice the ball diameter
};

#endif // CREATIONS_VERLET_FLUID_HPP
