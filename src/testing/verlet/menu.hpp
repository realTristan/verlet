#ifndef TESTING_VERLET_MENU_HPP
#define TESTING_VERLET_MENU_HPP

#include <objects/verlet/ball/colliders/circle.hpp>
#include <objects/verlet/ball/colliders/line.hpp>
#include <objects/verlet/bodies.hpp>
#include <interface/menu.hpp>
#include <testing/scene.hpp>

// Menu Testing Class. The buttons turn everything on and off
class MenuTesting
{
public:
    static void start()
    {
        MenuTesting testing;
        testing.scene.add_balls_over_time(BALLS);

        auto draw_frame = [&]()
        {
            testing.handle_input();
            testing.update();
            testing.draw();
        };

        testing.scene.run(draw_frame);
    }

private:
    // The window uses these, so they have to be deleted after it
    sf::Cursor arrow_cursor;
    sf::Cursor hand_cursor;

    Scene scene;
    Menu menu;

    CircleCollider circle = Scene::create_open_circle(CIRCLE_POSITION, CIRCLE_RADIUS, CIRCLE_THICKNESS);
    LineCollider line = LineCollider(LINE_POSITION, LINE_LENGTH, LINE_ANGLE, LINE_WIDTH);
    bool show_circle = false;
    bool show_line = false;

    // These are empty when they are turned off
    Body rope;
    Body cloth;
    Body soft_body;

    MenuTesting()
    {
        this->arrow_cursor.loadFromSystem(sf::Cursor::Arrow);
        this->hand_cursor.loadFromSystem(sf::Cursor::Hand);
    }

    void handle_input()
    {
        this->toggle(this->menu.circle_collider_button, &this->show_circle);
        this->toggle(this->menu.line_collider_button, &this->show_line);
        this->toggle(this->menu.rope_button, &this->rope, MenuTesting::create_rope);
        this->toggle(this->menu.cloth_button, &this->cloth, MenuTesting::create_cloth);
        this->toggle(this->menu.soft_body_button, &this->soft_body, MenuTesting::create_soft_body);

        this->scene.add_due_balls();

        bool is_hovered = this->menu.is_hovered(&this->scene.window);
        this->scene.window.setMouseCursor(is_hovered ? this->hand_cursor : this->arrow_cursor);

        // Clicking a button shouldn't add a ball behind it
        if (!is_hovered)
        {
            auto apply_colliders = [this](VerletBall *ball)
            {
                this->apply_colliders(ball);
            };

            this->scene.add_ball_on_click(BALLS, apply_colliders);
        }

        this->scene.drag_balls(sf::Mouse::Right);
        this->limit_balls();
    }

    // Flip a setting when its button is clicked
    void toggle(Button *button, bool *setting)
    {
        if (button->is_clicked(&this->scene.window, this->scene.mouse))
        {
            *setting = !*setting;
        }

        MenuTesting::show_setting(button, *setting);
    }

    // Create or delete a body when its button is clicked
    void toggle(Button *button, Body *body, Body (*create)(World *world))
    {
        if (button->is_clicked(&this->scene.window, this->scene.mouse))
        {
            if (body->balls.empty())
            {
                *body = create(&this->scene.world);
            }
            else
            {
                body->remove_from(&this->scene.world);
            }
        }

        MenuTesting::show_setting(button, !body->balls.empty());
    }

    static void show_setting(Button *button, bool is_on)
    {
        button->set_color(is_on ? CYAN : WHITE);
    }

    static Body create_rope(World *world)
    {
        Body rope = Bodies::create_rope(world, ROPE_START, ROPE_END, ROPE_BALLS);
        rope.balls.front()->is_pinned = true;

        return rope;
    }

    static Body create_cloth(World *world)
    {
        return Bodies::create_cloth(world, CLOTH_POSITION, CLOTH_BALLS, CLOTH_BALLS, CLOTH_SPACING);
    }

    static Body create_soft_body(World *world)
    {
        return Bodies::create_soft_circle(world, SOFT_BODY_POSITION, SOFT_BODY_RADIUS);
    }

    // Delete the oldest balls, but not the ones that are part of a body
    void limit_balls()
    {
        size_t body_balls = this->rope.balls.size() + this->cloth.balls.size() + this->soft_body.balls.size();

        while (this->scene.world.balls.size() > BALLS.count + body_balls)
        {
            VerletBall *oldest =
                Bodies::find_loose_ball(this->scene.world, {&this->rope, &this->cloth, &this->soft_body});

            if (oldest == nullptr)
            {
                return;
            }

            this->scene.world.remove_ball(oldest);
        }
    }

    void apply_colliders(VerletBall *ball)
    {
        if (this->show_circle)
        {
            this->circle.apply(ball);
        }

        if (this->show_line)
        {
            this->line.apply(ball);
        }
    }

    void update()
    {
        auto apply_colliders = [this](VerletBall *ball)
        {
            this->apply_colliders(ball);
        };

        this->scene.update(apply_colliders);
    }

    void draw()
    {
        sf::RenderWindow *window = &this->scene.window;
        Utils::draw_background(window);

        if (this->show_circle)
        {
            this->circle.draw(window);
        }

        if (this->show_line)
        {
            this->line.draw(window);
        }

        // The soft body covers the sticks that hold it up
        this->scene.draw_sticks();
        this->scene.draw_body(this->soft_body, PURPLE);
        this->scene.draw_balls();
        this->menu.draw(window);
    }

    static inline const Vec2D<float> CIRCLE_POSITION = Vec2D<float>(400.0f, 300.0f);
    static constexpr float CIRCLE_RADIUS = 295.0f;
    static constexpr float CIRCLE_THICKNESS = 2.0f;

    static inline const Vec2D<float> LINE_POSITION = Vec2D<float>(200.0f, 250.0f);
    static constexpr float LINE_LENGTH = 150.0f;
    static constexpr float LINE_ANGLE = 60.0f;
    static constexpr int LINE_WIDTH = 2;

    static inline const Vec2D<float> ROPE_START = Vec2D<float>(500.0f, 100.0f);
    static inline const Vec2D<float> ROPE_END = Vec2D<float>(600.0f, 200.0f);
    static constexpr int ROPE_BALLS = 15;

    static inline const Vec2D<float> CLOTH_POSITION = Vec2D<float>(300.0f, 60.0f);
    static constexpr int CLOTH_BALLS = 15;
    static constexpr float CLOTH_SPACING = 12.0f;

    static inline const Vec2D<float> SOFT_BODY_POSITION = Vec2D<float>(400.0f, 400.0f);
    static constexpr float SOFT_BODY_RADIUS = 50.0f;

    static inline const BallSettings BALLS = {
        .count = 100,
        .radius = 4.0f,
        .position = Vec2D<float>(200.0f, 200.0f),
    };
};

#endif // TESTING_VERLET_MENU_HPP
