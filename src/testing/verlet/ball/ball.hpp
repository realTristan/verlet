#ifndef TESTING_VERLET_BALL_HPP
#define TESTING_VERLET_BALL_HPP

#include <objects/verlet/ball/ball.hpp>
#include <testing/scene.hpp>

// Verlet Ball Testing Class
class VerletBallTesting
{
public:
    static void start()
    {
        // There is nothing to collide with in this one
        auto draw_colliders = [](sf::RenderWindow *)
        {
        };

        auto apply_colliders = [](VerletBall *)
        {
        };

        Scene::start(BALLS, draw_colliders, apply_colliders);
    }

private:
    static inline const BallSettings BALLS = {
        .count = 20,
        .radius = 10.0f,
        .position = Vec2D<float>(400.0f, 100.0f),
    };
};

#endif // TESTING_VERLET_BALL_HPP
