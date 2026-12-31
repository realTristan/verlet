#ifndef CREATIONS_SOFT_BODY_HPP
#define CREATIONS_SOFT_BODY_HPP

#include <objects/verlet/bodies.hpp>
#include <objects/verlet/ball/colliders/screen.hpp>
#include <utils/colors.hpp>
#include <iterator>
#include <vector>
#include <testing/scene.hpp>

// Some boxes and circles that wobble. Drag them around and throw them
class SoftBodyCreation
{
public:
    static void start()
    {
        Scene scene;
        std::vector<ColoredBody> bodies = SoftBodyCreation::create_bodies(&scene.world);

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

            for (const ColoredBody &colored : bodies)
            {
                scene.draw_body(colored.body, colored.color);
            }

            scene.draw_balls();
        };

        scene.run(draw_frame);
    }

private:
    struct ColoredBody
    {
        Body body;
        Color color;
    };

    static std::vector<ColoredBody> create_bodies(World *world)
    {
        const Color COLORS[] = {BLUE, GREEN, PURPLE, ORANGE, RED, CYAN};
        std::vector<ColoredBody> bodies;

        for (int i = 0; i < BODY_COUNT; i++)
        {
            int column = i % BODIES_PER_ROW;
            int row = i / BODIES_PER_ROW;
            Vec2D<float> offset = Vec2D<float>(column, row) * BODY_SPACING;
            Color color = COLORS[i % std::size(COLORS)];
            bodies.push_back(
                {SoftBodyCreation::create_body(world, FIRST_POSITION + offset, i, color), color});
        }

        return bodies;
    }

    // Every second one is a circle
    static Body create_body(World *world, Vec2D<float> center, int index, Color color)
    {
        if (index % 2 == 0)
        {
            return Bodies::create_soft_circle(world, center, CIRCLE_RADIUS, STIFFNESS, BALL_RADIUS, color);
        }

        return Bodies::create_soft_box(world, center, BOX_SIZE, STIFFNESS, BALL_RADIUS, color);
    }

    static constexpr int BODY_COUNT = 8;
    static constexpr int BODIES_PER_ROW = 4;
    static constexpr float BODY_SPACING = 190.0f;
    static inline const Vec2D<float> FIRST_POSITION = Vec2D<float>(110.0f, 100.0f);

    static constexpr float BALL_RADIUS = 5.0f;
    static constexpr float CIRCLE_RADIUS = 55.0f;
    static constexpr float BOX_SIZE = 100.0f;
    static constexpr float STIFFNESS = 0.004f;
};

#endif // CREATIONS_SOFT_BODY_HPP
