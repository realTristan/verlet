#ifndef TESTING_VERLET_BALL_COLLIDERS_RECT_CLOSED_HPP
#define TESTING_VERLET_BALL_COLLIDERS_RECT_CLOSED_HPP

#include <objects/verlet/ball/colliders/rect.hpp>
#include <testing/scene.hpp>

// Closed Rect Collider Testing
class ClosedRectColliderTesting
{
public:
    static void start()
    {
        RectCollider rect(RECT_POSITION, RECT_SIZE, false, 1.0f, WHITE);

        auto draw_colliders = [&](sf::RenderWindow *window)
        {
            rect.draw(window);
        };

        auto apply_colliders = [&](VerletBall *ball)
        {
            rect.apply(ball);
        };

        Scene::start(BALLS, draw_colliders, apply_colliders);
    }

private:
    static inline const Vec2D<float> RECT_POSITION = Vec2D<float>(250.0f, 350.0f);
    static inline const Vec2D<float> RECT_SIZE = Vec2D<float>(300.0f, 100.0f);

    static inline const BallSettings BALLS = {
        .count = 100,
        .radius = 6.0f,
        .position = Vec2D<float>(350.0f, 200.0f),
        .offset = Vec2D<float>(1.0f, 0.0f),
    };
};

#endif // TESTING_VERLET_BALL_COLLIDERS_RECT_CLOSED_HPP
