#ifndef CREATIONS_FIELD_OF_CIRCLES_HPP
#define CREATIONS_FIELD_OF_CIRCLES_HPP

#include <objects/verlet/ball/colliders/circle.hpp>
#include <testing/scene.hpp>
#include <vector>

class FieldOfCirclesCreation
{
public:
    static void start()
    {
        std::vector<CircleCollider> circles = FieldOfCirclesCreation::create_circles();

        auto draw_colliders = [&](sf::RenderWindow *window)
        {
            for (CircleCollider &circle : circles)
            {
                circle.draw(window);
            }
        };

        auto apply_colliders = [&](VerletBall *ball)
        {
            for (CircleCollider &circle : circles)
            {
                circle.apply(ball);
            }
        };

        Scene::start(BALLS, draw_colliders, apply_colliders);
    }

private:
    // Create a row of circles
    static std::vector<CircleCollider> create_circles()
    {
        std::vector<CircleCollider> circles;

        for (int i = 0; i < CIRCLE_COUNT; i++)
        {
            Vec2D<float> position = FIRST_CIRCLE_POSITION + CIRCLE_OFFSET * i;
            circles.push_back(Scene::create_closed_circle(position, CIRCLE_RADIUS));
        }

        return circles;
    }

    static constexpr int CIRCLE_COUNT = 4;
    static constexpr float CIRCLE_RADIUS = 100.0f;
    static inline const Vec2D<float> FIRST_CIRCLE_POSITION = Vec2D<float>(170.0f, 400.0f);
    static inline const Vec2D<float> CIRCLE_OFFSET = Vec2D<float>(150.0f, 0.0f);

    static inline const BallSettings BALLS = {
        .count = 50,
        .radius = 5.0f,
        .position = Vec2D<float>(150.0f, 200.0f),
        .offset = Vec2D<float>(2.0f, 0.0f),
    };
};

#endif // CREATIONS_FIELD_OF_CIRCLES_HPP
