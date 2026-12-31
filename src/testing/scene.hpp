#ifndef TESTING_SCENE_HPP
#define TESTING_SCENE_HPP

#include <objects/verlet/ball/colliders/circle.hpp>
#include <objects/verlet/ball/ball.hpp>
#include <physics/vector2d.h>
#include <objects/limiter.hpp>
#include <testing/events.hpp>
#include <testing/config.hpp>
#include <testing/utils.hpp>
#include <SFML/Graphics.hpp>
#include <utils/colors.hpp>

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

// A window with balls in it. This is everything that the creations and tests share
class Scene
{
public:
    sf::RenderWindow window;
    VerletBallVector balls;

    Scene() : window(sf::VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), WINDOW_TITLE)
    {
        this->window.setFramerateLimit(FPS);
    }

    ~Scene()
    {
        Utils::delete_verlet_balls(&this->balls);
    }

    // Start a scene where balls are added over time and on click. Every frame it calls
    // draw_colliders(window), and every substep it calls apply_colliders(ball)
    template <typename Draw, typename Apply>
    static void start(const BallSettings &settings, Draw draw_colliders, Apply apply_colliders)
    {
        Scene scene;
        ObjectLimiter limiter(settings.count);
        scene.add_balls_over_time(settings);

        auto update_ball = [&](VerletBall *ball)
        {
            ball->step(&scene.balls);
            apply_colliders(ball);
        };

        auto draw_frame = [&]()
        {
            Utils::draw_background(&scene.window);
            scene.add_balls(settings);
            limiter.update(&scene.balls);

            draw_colliders(&scene.window);
            scene.update_balls(update_ball);
            Utils::draw_verlet_balls(&scene.window, &scene.balls);
        };

        scene.run(draw_frame);
    }

    // Call draw_frame() once per frame, until the window is closed
    template <typename Draw>
    void run(Draw draw_frame)
    {
        while (this->window.isOpen())
        {
            Events::check_close(&this->window);
            draw_frame();
            this->window.display();
        }
    }

    // Call update_ball(ball) for every ball, once per substep
    template <typename Update>
    void update_balls(Update update_ball)
    {
        for (int i = 0; i < SUBSTEPS; i++)
        {
            for (VerletBall *ball : this->balls)
            {
                update_ball(ball);
            }
        }
    }

    // Start adding balls. They are added by Utils::spawn_verlet_balls
    void add_balls_over_time(const BallSettings &settings)
    {
        Utils::auto_add_verlet_balls(&this->balls,
                                     settings.position,
                                     settings.count,
                                     settings.radius,
                                     settings.interval,
                                     settings.offset,
                                     settings.random_color,
                                     settings.color);
    }

    // Add the balls that are due, and a ball where the mouse is clicked
    void add_balls(const BallSettings &settings)
    {
        Utils::spawn_verlet_balls(&this->balls);
        Utils::add_verlet_ball_on_click(
            &this->window, &this->balls, settings.radius, settings.random_color, settings.color);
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
};

#endif // TESTING_SCENE_HPP
