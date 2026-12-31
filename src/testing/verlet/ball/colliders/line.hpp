#ifndef TESTING_VERLET_BALL_COLLIDERS_LINE_HPP
#define TESTING_VERLET_BALL_COLLIDERS_LINE_HPP

#include <objects/verlet/ball/colliders/line.hpp>
#include <testing/scene.hpp>

// Line Collider Testing Class
class LineColliderTesting
{
public:
    static void start()
    {
        LineCollider line(LINE_POSITION, LINE_LENGTH, LINE_ANGLE, LINE_WIDTH);

        auto draw_colliders = [&](sf::RenderWindow *window)
        {
            line.draw(window);
        };

        auto apply_colliders = [&](VerletBall *ball)
        {
            line.apply(ball);
        };

        Scene::start(BALLS, draw_colliders, apply_colliders);
    }

private:
    static inline const Vec2D<float> LINE_POSITION = Vec2D<float>(200.0f, 250.0f);
    static constexpr float LINE_LENGTH = 150.0f;
    static constexpr float LINE_ANGLE = 15.0f;
    static constexpr int LINE_WIDTH = 5;

    static inline const BallSettings BALLS = {
        .count = 100,
        .radius = 4.0f,
        .position = Vec2D<float>(200.0f, 200.0f),
    };
};

#endif // TESTING_VERLET_BALL_COLLIDERS_LINE_HPP
