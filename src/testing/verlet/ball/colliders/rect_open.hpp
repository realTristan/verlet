#ifndef TESTING_VERLET_BALL_COLLIDERS_RECT_OPEN_HPP
#define TESTING_VERLET_BALL_COLLIDERS_RECT_OPEN_HPP

#include <objects/verlet/ball/colliders/rect.hpp>
#include <testing/scene.hpp>

// Open Rect Collider Testing
class OpenRectColliderTesting
{
public:
    static void start()
    {
        RectCollider rect(RECT_POSITION, RECT_SIZE, true);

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
    static inline const Vec2D<float> RECT_POSITION = Vec2D<float>(200.0f, 150.0f);
    static inline const Vec2D<float> RECT_SIZE = Vec2D<float>(400.0f, 300.0f);

    static inline const BallSettings BALLS = {
        .count = 200,
        .radius = 6.0f,
        .position = Vec2D<float>(300.0f, 200.0f),
    };
};

#endif // TESTING_VERLET_BALL_COLLIDERS_RECT_OPEN_HPP
