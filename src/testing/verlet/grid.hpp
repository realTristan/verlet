#ifndef TESTING_VERLET_GRID_HPP
#define TESTING_VERLET_GRID_HPP

#include <objects/verlet/ball/colliders/circle.hpp>
#include <objects/verlet/ball/colliders/line.hpp>
#include <objects/verlet/ball/ball.hpp>
#include <objects/verlet/grid.hpp>
#include <objects/limiter.hpp>
#include <testing/scene.hpp>

// Grid Testing Class
class GridTesting
{
public:
    static void start()
    {
        CircleCollider circle = Scene::create_open_circle(CIRCLE_POSITION, CIRCLE_RADIUS, CIRCLE_THICKNESS);
        LineCollider line(LINE_POSITION, LINE_LENGTH, LINE_ANGLE, LINE_WIDTH);

        // Start with two balls. The rest is added on click
        Scene scene;
        scene.balls.push_back(new VerletBall(BALL_POSITION, BALL_RADIUS));
        scene.balls.push_back(new VerletBall(BALL_POSITION, BALL_RADIUS));

        Grid<VerletBall> grid(WINDOW_WIDTH, WINDOW_HEIGHT, GRID_CELL_SIZE);
        grid.fill(scene.balls);

        ObjectLimiter limiter(MAX_BALLS);

        auto update_ball = [&](VerletBall *ball)
        {
            ball->step_with_grid(&grid);
            circle.apply(ball);
            line.apply(ball);
        };

        auto draw_frame = [&]()
        {
            Utils::draw_background(&scene.window);
            Utils::add_verlet_ball_on_click(&scene.window, &scene.balls, BALL_RADIUS, true);
            limiter.update(&scene.balls, &grid);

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

    static constexpr int MAX_BALLS = 100;
    static constexpr float BALL_RADIUS = 4.0f;
    static inline const Vec2D<float> BALL_POSITION = Vec2D<float>(200.0f, 200.0f);

    static constexpr int GRID_CELL_SIZE = 16; // Twice the ball diameter
};

#endif // TESTING_VERLET_GRID_HPP
