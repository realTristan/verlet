#ifndef TESTING_SCENE_HPP
#define TESTING_SCENE_HPP

#include <objects/verlet/ball/colliders/circle.hpp>
#include <objects/verlet/ball/ball.hpp>
#include <objects/verlet/renderer.hpp>
#include <objects/verlet/world.hpp>
#include <physics/vector2d.h>
#include <objects/limiter.hpp>
#include <interface/mouse.hpp>
#include <interface/mouse_input.hpp>
#include <testing/events.hpp>
#include <testing/config.hpp>
#include <testing/utils.hpp>
#include <SFML/Graphics.hpp>
#include <utils/colors.hpp>
#include <utils/fixed_clock.hpp>
#include <utils/time.h>

// The balls that get added to a scene over time
struct BallSettings
{
    int count;
    float radius;
    Vec2D<float> position;
    Vec2D<float> offset = Vec2D<float>(0.0f, 0.0f);
    int interval = 100; // Milliseconds
    bool random_color = true;
    Color color = CYAN;
};

// A window with a world in it. This is everything that the creations and tests share
class Scene
{
public:
    sf::RenderWindow window;
    MouseInput mouse;
    World world = World(WINDOW_WIDTH, WINDOW_HEIGHT);

    Scene() : window(sf::VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), WINDOW_TITLE)
    {
        this->window.setFramerateLimit(FPS);
    }

    ~Scene()
    {
        // The world deletes the balls, but they shouldn't be added anymore
        Utils::stop_adding_balls(&this->world.balls);
    }

    // Start a scene where balls are added over time and on click, and can be dragged with
    // the right mouse button. Every frame it calls draw_colliders(window), and every step it
    // calls apply_colliders(ball)
    template <typename Draw, typename Apply>
    static void start(const BallSettings &settings, Draw draw_colliders, Apply apply_colliders)
    {
        Scene scene;
        ObjectLimiter limiter(settings.count);
        scene.add_balls_over_time(settings);

        auto draw_frame = [&]()
        {
            scene.add_due_balls();
            scene.add_ball_on_click(settings, apply_colliders);
            scene.limit_balls(limiter);
            scene.drag_balls(sf::Mouse::Right);
            scene.update(apply_colliders);

            Utils::draw_background(&scene.window);
            draw_colliders(&scene.window);
            scene.draw_balls();
        };

        scene.run(draw_frame);
    }

    // Call draw_frame() once per frame, until the window is closed
    template <typename Draw>
    void run(Draw draw_frame)
    {
        this->last_frame = Time::now();

        while (this->window.isOpen())
        {
            Events::handle(&this->window, &this->mouse);
            draw_frame();
            this->window.display();
        }
    }

    // Do all of the steps for this frame. It calls apply_colliders(ball) for every ball
    template <typename Apply>
    void update(Apply apply_colliders)
    {
        auto do_nothing = []()
        {
        };

        this->update(do_nothing, apply_colliders);
    }

    // Same as above, and also calls before_step() at the start of every step
    template <typename Before, typename Apply>
    void update(Before before_step, Apply apply_colliders)
    {
        double now = Time::now();
        int steps = this->clock.advance(now - this->last_frame);
        this->last_frame = now;

        for (int i = 0; i < steps; i++)
        {
            before_step();
            this->world.step(FixedClock::TIME_STEP, apply_colliders);
            this->drag.pull(&this->world, apply_colliders);
        }
    }

    // Start adding balls. They are added by add_due_balls
    void add_balls_over_time(const BallSettings &settings)
    {
        Utils::auto_add_verlet_balls(&this->world.balls,
                                     settings.position,
                                     settings.count,
                                     settings.radius,
                                     settings.interval,
                                     settings.offset,
                                     settings.random_color,
                                     settings.color);
    }

    // Add the balls that are due
    void add_due_balls()
    {
        Utils::spawn_verlet_balls(&this->world.balls);
    }

    // Add a ball where the mouse is clicked
    template <typename Apply>
    void add_ball_on_click(const BallSettings &settings, Apply apply_colliders)
    {
        VerletBall *ball = Utils::add_verlet_ball_on_click(&this->window,
                                                           this->mouse,
                                                           &this->world.balls,
                                                           settings.radius,
                                                           settings.random_color,
                                                           settings.color);

        // Start on the right side of the colliders. Otherwise the first step moves the ball
        // there, which shoots it across the window
        if (ball != nullptr)
        {
            apply_colliders(ball);
            ball->stop();
        }
    }

    // Delete the oldest balls if there are too many
    void limit_balls(const ObjectLimiter &limiter)
    {
        while ((int)this->world.balls.size() > limiter.max_objects)
        {
            this->world.remove_ball(this->world.balls.front());
        }
    }

    // Drag balls with a mouse button
    void drag_balls(sf::Mouse::Button button)
    {
        this->drag.update(&this->window, &this->world, this->mouse, button);
    }

    void draw_balls()
    {
        Renderer::draw_balls(&this->window, this->world.balls, this->clock.get_progress());
    }

    void draw_sticks(Color color = WHITE)
    {
        Renderer::draw_sticks(&this->window, this->world.sticks, color, this->clock.get_progress());
    }

    void draw_body(const Body &body, Color color)
    {
        Renderer::draw_body(&this->window, body, color, this->clock.get_progress());
    }

    // Create an empty circle that keeps the balls inside of it
    static CircleCollider create_open_circle(Vec2D<float> position,
                                             float radius,
                                             float thickness = 1.0f,
                                             Color color = WHITE)
    {
        CircleCollider circle(position, radius, thickness);
        circle.set_outline_color(color);
        circle.disable_outside_collision();

        return circle;
    }

    // Create a filled circle that keeps the balls outside of it
    static CircleCollider create_closed_circle(Vec2D<float> position, float radius, Color color = WHITE)
    {
        CircleCollider circle(position, radius);
        circle.set_outline_width(0.0f);
        circle.set_fill_color(color);
        circle.enable_outside_collision();
        circle.disable_inside_collision();

        return circle;
    }

private:
    MouseDrag drag;
    FixedClock clock;
    double last_frame = 0.0;
};

#endif // TESTING_SCENE_HPP
