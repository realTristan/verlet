#ifndef CREATIONS_ROTATING_BALL_HPP
#define CREATIONS_ROTATING_BALL_HPP

#include <objects/verlet/ball/colliders/circle.hpp>
#include <objects/verlet/ball/ball.hpp>
#include <interface/components/text.hpp>
#include <testing/scene.hpp>
#include <utils/colors.hpp>

class RotatingBallCreation
{
public:
    static void start()
    {
        CircleCollider circle = Scene::create_open_circle(CIRCLE_POSITION, CIRCLE_RADIUS);
        Text text("Rotating Ball", TEXT_POSITION, TEXT_SIZE);

        Scene scene;
        scene.balls.push_back(new VerletBall(BALL_POSITION, BALL_RADIUS));

        auto update_ball = [&](VerletBall *ball)
        {
            RotatingBallCreation::rotate(ball, circle);
            ball->step(&scene.balls);
            circle.apply(ball);
        };

        auto draw_frame = [&]()
        {
            scene.window.clear(Colors::to_sf(BACKGROUND_COLOR));
            text.draw(&scene.window);
            circle.draw(&scene.window);
            scene.update_balls(update_ball);
            Utils::draw_verlet_balls(&scene.window, &scene.balls);
        };

        scene.run(draw_frame);
    }

private:
    // Push the ball along the circle, so that it never stops rotating
    static void rotate(VerletBall *ball, const CircleCollider &circle)
    {
        if (ball->velocity.magnitude() >= ROTATION_SPEED)
        {
            return;
        }

        Vec2D<float> offset = (ball->current_position - circle.position) / circle.radius;
        Vec2D<float> direction = Vec2D<float>(-offset.y, offset.x);
        ball->accelerate(direction * ROTATION_ACCELERATION);
    }

    static inline const Vec2D<float> CIRCLE_POSITION = Vec2D<float>(400.0f, 300.0f);
    static constexpr float CIRCLE_RADIUS = 295.0f;

    static inline const Vec2D<float> BALL_POSITION = Vec2D<float>(200.0f, 100.0f);
    static constexpr float BALL_RADIUS = 5.0f;

    static constexpr float ROTATION_ACCELERATION = 15.0f; // Has to be stronger than gravity
    static constexpr float ROTATION_SPEED = 8.0f;

    static inline const Vec2D<float> TEXT_POSITION = Vec2D<float>(250.0f, 265.0f);
    static constexpr int TEXT_SIZE = 50;
};

#endif // CREATIONS_ROTATING_BALL_HPP
