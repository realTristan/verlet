#ifndef CREATIONS_CLOTH_HPP
#define CREATIONS_CLOTH_HPP

#include <objects/verlet/bodies.hpp>
#include <objects/verlet/ball/colliders/screen.hpp>
#include <testing/scene.hpp>

// A cloth that can be pulled around with the mouse. Pull hard enough to rip it
class ClothCreation
{
public:
    static void start()
    {
        Scene scene;
        Bodies::create_cloth(&scene.world, POSITION, COLUMNS, ROWS, SPACING, BALL_RADIUS);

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
            scene.draw_sticks(CYAN);
        };

        scene.run(draw_frame);
    }

private:
    static inline const Vec2D<float> POSITION = Vec2D<float>(150.0f, 60.0f);
    static constexpr int COLUMNS = 43;
    static constexpr int ROWS = 28;
    static constexpr float SPACING = 12.0f;
    static constexpr float BALL_RADIUS = 2.0f;
};

#endif // CREATIONS_CLOTH_HPP
