#ifndef TESTING_VERLET_BALL_COLLIDERS_CIRCLE_CLOSED_HPP
#define TESTING_VERLET_BALL_COLLIDERS_CIRCLE_CLOSED_HPP

#include <objects/verlet/ball/colliders/circle.hpp>
#include <testing/scene.hpp>

// Closed Circle Collider Testing
class ClosedCircleColliderTesting
{
public:
    static void start()
    {
        CircleCollider circle = Scene::create_closed_circle(CIRCLE_POSITION, CIRCLE_RADIUS);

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
    static inline const Vec2D<float> CIRCLE_POSITION = Vec2D<float>(200.0f, 400.0f);
    static constexpr float CIRCLE_RADIUS = 100.0f;

    static inline const BallSettings BALLS = {
        .count = 50,
        .radius = 5.0f,
        .position = Vec2D<float>(150.0f, 200.0f),
        .offset = Vec2D<float>(2.0f, 0.0f),
    };
};

#endif // TESTING_VERLET_BALL_COLLIDERS_CIRCLE_CLOSED_HPP
