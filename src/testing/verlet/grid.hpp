#ifndef TESTING_VERLET_GRID_HPP
#define TESTING_VERLET_GRID_HPP

#include <objects/verlet/ball/colliders/screen.hpp>
#include <testing/scene.hpp>

// Grid Testing Class. The world uses the grid, so this has enough balls to need it
class GridTesting
{
public:
    static void start()
    {
        ScreenCollider screen(WINDOW_WIDTH, WINDOW_HEIGHT);

        // The edges of the window are already visible
        auto draw_colliders = [](sf::RenderWindow *)
        {
        };

        auto apply_colliders = [&](VerletBall *ball)
        {
            screen.apply(ball);
        };

        Scene::start(BALLS, draw_colliders, apply_colliders);
    }

private:
    static inline const BallSettings BALLS = {
        .count = 2000,
        .radius = 4.0f,
        .position = Vec2D<float>(20.0f, 20.0f),
        .offset = Vec2D<float>(0.35f, 0.0f),
        .interval = 2,
    };
};

#endif // TESTING_VERLET_GRID_HPP
