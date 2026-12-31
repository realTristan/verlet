#ifndef CREATIONS_ROPE_HPP
#define CREATIONS_ROPE_HPP

#include <objects/verlet/bodies.hpp>
#include <objects/verlet/ball/colliders/screen.hpp>
#include <testing/scene.hpp>

// A rope with a weight, and a bridge that catches some balls. Drag any of them
class RopeCreation
{
public:
    static void start()
    {
        Scene scene;
        RopeCreation::create_pendulum(&scene.world);
        RopeCreation::create_bridge(&scene.world);

        ScreenCollider screen(WINDOW_WIDTH, WINDOW_HEIGHT);

        auto apply_colliders = [&](VerletBall *ball)
        {
            screen.apply(ball);
        };

        auto draw_frame = [&]()
        {
            scene.drag_balls(sf::Mouse::Left);
            scene.update(apply_colliders);

            Utils::draw_background(&scene.window);
            scene.draw_sticks();
            scene.draw_balls();
        };

        scene.run(draw_frame);
    }

private:
    // Hang a rope from its first ball, with a big ball on the end
    static void create_pendulum(World *world)
    {
        Body rope = Bodies::create_rope(world, ROPE_START, ROPE_END, ROPE_BALLS);
        VerletBall *weight = world->add_ball(WEIGHT_POSITION, WEIGHT_RADIUS, RED);

        rope.balls.front()->is_pinned = true;
        world->add_stick(rope.balls.back(), weight);
    }

    // Hang a rope from both of its ends, and drop some balls on it
    static void create_bridge(World *world)
    {
        Body bridge = Bodies::create_rope(world, BRIDGE_START, BRIDGE_END, BRIDGE_BALLS);
        bridge.balls.front()->is_pinned = true;
        bridge.balls.back()->is_pinned = true;

        for (int i = 0; i < DROPPED_BALLS; i++)
        {
            Vec2D<float> offset = Vec2D<float>(i * DROPPED_SPACING, 0.0f);
            world->add_ball(DROPPED_POSITION + offset, DROPPED_RADIUS, Colors::random_color());
        }
    }

    static inline const Vec2D<float> ROPE_START = Vec2D<float>(200.0f, 50.0f);
    static inline const Vec2D<float> ROPE_END = Vec2D<float>(400.0f, 90.0f);
    static constexpr int ROPE_BALLS = 20;

    static inline const Vec2D<float> WEIGHT_POSITION = Vec2D<float>(430.0f, 96.0f);
    static constexpr float WEIGHT_RADIUS = 20.0f;

    // The balls touch each other, so that nothing falls through
    static inline const Vec2D<float> BRIDGE_START = Vec2D<float>(100.0f, 400.0f);
    static inline const Vec2D<float> BRIDGE_END = Vec2D<float>(700.0f, 400.0f);
    static constexpr int BRIDGE_BALLS = 76;

    static inline const Vec2D<float> DROPPED_POSITION = Vec2D<float>(470.0f, 200.0f);
    static constexpr int DROPPED_BALLS = 8;
    static constexpr float DROPPED_RADIUS = 12.0f;
    static constexpr float DROPPED_SPACING = 26.0f;
};

#endif // CREATIONS_ROPE_HPP
