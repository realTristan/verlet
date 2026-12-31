#ifndef TESTING_VERLET_BALL_COLLIDERS_CIRCLE_OPEN_HPP
#define TESTING_VERLET_BALL_COLLIDERS_CIRCLE_OPEN_HPP

#include <objects/verlet/ball/colliders/circle.hpp>
#include <testing/scene.hpp>

// Open Circle Collider Testing
class OpenCircleColliderTesting
{
public:
    static void start()
    {
        CircleCollider circle = Scene::create_open_circle(CIRCLE_POSITION, CIRCLE_RADIUS, CIRCLE_THICKNESS);

        auto draw_colliders = [&](sf::RenderWindow *window)
        {
            circle.draw(window);
        };

        auto apply_colliders = [&](VerletBall *ball)
        {
            circle.apply(ball);
        };

        Scene::start(BALLS, draw_colliders, apply_colliders);
    }

private:
    static inline const Vec2D<float> CIRCLE_POSITION = Vec2D<float>(400.0f, 300.0f);
    static constexpr float CIRCLE_RADIUS = 295.0f;
    static constexpr float CIRCLE_THICKNESS = 2.0f;

    static inline const BallSettings BALLS = {
        .count = 100,
        .radius = 4.0f,
        .position = Vec2D<float>(200.0f, 200.0f),
    };
};

#endif // TESTING_VERLET_BALL_COLLIDERS_CIRCLE_OPEN_HPP
