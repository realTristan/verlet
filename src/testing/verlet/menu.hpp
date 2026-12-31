#ifndef TESTING_VERLET_MENU_HPP
#define TESTING_VERLET_MENU_HPP

#include <objects/verlet/ball/colliders/circle.hpp>
#include <objects/verlet/ball/colliders/line.hpp>
#include <interface/menu.hpp>
#include <testing/scene.hpp>

// Menu Testing Class
class MenuTesting
{
public:
    static void start()
    {
        CircleCollider circle = Scene::create_open_circle(CIRCLE_POSITION, CIRCLE_RADIUS, CIRCLE_THICKNESS);
        LineCollider line(LINE_POSITION, LINE_LENGTH, LINE_ANGLE, LINE_WIDTH);

        Menu menu;
        bool show_circle = false;
        bool show_line = false;

        auto draw_colliders = [&](sf::RenderWindow *window)
        {
            menu.draw(window);
            MenuTesting::toggle_on_click(window, menu.circle_collider_button, &show_circle);
            MenuTesting::toggle_on_click(window, menu.line_collider_button, &show_line);

            if (show_circle)
            {
                circle.draw(window);
            }

            if (show_line)
            {
                line.draw(window);
            }
        };

        auto apply_colliders = [&](VerletBall *ball)
        {
            if (show_circle)
            {
                circle.apply(ball);
            }

            if (show_line)
            {
                line.apply(ball);
            }
        };

        Scene::start(BALLS, draw_colliders, apply_colliders);
    }

private:
    // Flip a setting when its button is clicked
    static void toggle_on_click(sf::RenderWindow *window, Button *button, bool *setting)
    {
        if (button->is_clicked(window))
        {
            *setting = !*setting;
        }
    }

    static inline const Vec2D<float> CIRCLE_POSITION = Vec2D<float>(400.0f, 300.0f);
    static constexpr float CIRCLE_RADIUS = 295.0f;
    static constexpr float CIRCLE_THICKNESS = 2.0f;

    static inline const Vec2D<float> LINE_POSITION = Vec2D<float>(200.0f, 250.0f);
    static constexpr float LINE_LENGTH = 150.0f;
    static constexpr float LINE_ANGLE = 60.0f;
    static constexpr int LINE_WIDTH = 2;

    static inline const BallSettings BALLS = {
        .count = 100,
        .radius = 4.0f,
        .position = Vec2D<float>(200.0f, 200.0f),
    };
};

#endif // TESTING_VERLET_MENU_HPP
