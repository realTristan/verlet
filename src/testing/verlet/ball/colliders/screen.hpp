#ifndef TESTING_VERLET_BALL_COLLIDERS_SCREEN_HPP
#define TESTING_VERLET_BALL_COLLIDERS_SCREEN_HPP

#include <objects/verlet/ball/colliders/screen.hpp>
#include <testing/scene.hpp>

// Screen Collider Testing Class
class ScreenColliderTesting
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
        .count = 50,
        .radius = 10.0f,
        .position = Vec2D<float>(200.0f, 200.0f),
        .offset = Vec2D<float>(10.0f, 0.0f),
    };
};

#endif // TESTING_VERLET_BALL_COLLIDERS_SCREEN_HPP
