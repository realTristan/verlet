#ifndef TESTING_UTILS_HPP
#define TESTING_UTILS_HPP

#include <objects/verlet/ball/ball.hpp>
#include <physics/vector2d.h>
#include <testing/config.hpp>
#include <SFML/Graphics.hpp>
#include <utils/colors.hpp>
#include <utils/time.h>
#include <vector>

// Utils Class
class Utils
{
public:
    // Automatically add balls to the array. They are added by spawn_verlet_balls,
    // which has to be called once per frame
    static void auto_add_verlet_balls(std::vector<VerletBall *> *balls,
                                      Vec2D<float> ball_vector,
                                      int ball_count,
                                      int ball_radius,
                                      int interval = 100,
                                      Vec2D<float> offset = Vec2D<float>(0, 0),
                                      bool random_color = false,
                                      Color ball_color = CYAN)
    {
        Spawner spawner;
        spawner.balls = balls;
        spawner.ball_vector = ball_vector;
        spawner.ball_count = ball_count;
        spawner.ball_radius = ball_radius;
        spawner.interval = interval / 1000.0;
        spawner.offset = offset;
        spawner.random_color = random_color;
        spawner.ball_color = ball_color;
        spawner.next_time = Time::now() + spawner.interval;
        spawners().push_back(spawner);
    }

    // Add the balls that are due. This is done by the render loop instead of by another
    // thread, since the physics reads the same array
    static void spawn_verlet_balls(std::vector<VerletBall *> *balls)
    {
        double now = Time::now();

        for (Spawner &spawner : spawners())
        {
            while (spawner.balls == balls && spawner.added < spawner.ball_count && spawner.next_time <= now)
            {
                Color color = spawner.random_color ? Colors::random_color() : spawner.ball_color;
                VerletBall *ball =
                    new VerletBall(spawner.ball_vector + spawner.offset * spawner.added, spawner.ball_radius);
                ball->set_fill_color(color);
                balls->push_back(ball);
                spawner.next_time += spawner.interval;
                spawner.added++;
            }
        }
    }

    // Delete all the balls, and stop adding new ones
    static void delete_verlet_balls(std::vector<VerletBall *> *balls)
    {
        std::erase_if(spawners(),
                      [balls](const Spawner &spawner)
        {
            return spawner.balls == balls;
        });

        for (VerletBall *ball : *balls)
        {
            delete ball;
        }

        balls->clear();
    }

    // Draw all the balls
    static void draw_verlet_balls(sf::RenderWindow *window, std::vector<VerletBall *> *balls)
    {
        for (VerletBall *ball : *balls)
        {
            ball->draw(window);
        }
    }

    // Add a ball on click
    static void add_verlet_ball_on_click(sf::RenderWindow *window,
                                         std::vector<VerletBall *> *balls,
                                         int ball_radius,
                                         bool random_color = false,
                                         Color ball_color = CYAN)
    {
        // Check if mouse button clicked
        if (!sf::Mouse::isButtonPressed(sf::Mouse::Left))
        {
            return;
        }

        // Add a ball
        sf::Vector2i mouse_position = sf::Mouse::getPosition(*window);
        Vec2D<float> ball_pos = Vec2D<float>(mouse_position.x, mouse_position.y);
        Color color = ball_color;

        if (random_color)
        {
            color = Colors::random_color();
        }

        VerletBall *ball = new VerletBall(ball_pos, ball_radius);
        ball->set_fill_color(color);
        balls->push_back(ball);
    }

    // Draw the background
    static void draw_background(sf::RenderWindow *window)
    {
        window->clear();

        // Every square looks the same, so reuse one
        sf::RectangleShape rectangle(sf::Vector2f(50, 50));
        rectangle.setFillColor(Colors::to_sf(BACKGROUND_COLOR));
        rectangle.setOutlineThickness(1);
        rectangle.setOutlineColor(sf::Color(50, 50, 50));

        for (int x = 0; x < WINDOW_WIDTH; x += 50)
        {
            for (int y = 0; y < WINDOW_HEIGHT; y += 50)
            {
                rectangle.setPosition(sf::Vector2f(x, y));
                window->draw(rectangle);
            }
        }
    }

private:
    // The settings for a group of balls that get added over time
    struct Spawner
    {
        std::vector<VerletBall *> *balls = nullptr;
        Vec2D<float> ball_vector;
        int ball_count = 0;
        int ball_radius = 0;
        double interval = 0.0;
        Vec2D<float> offset;
        bool random_color = false;
        Color ball_color;
        double next_time = 0.0;
        int added = 0;
    };

    static std::vector<Spawner> &spawners()
    {
        static std::vector<Spawner> spawners;

        return spawners;
    }
};

#endif // TESTING_UTILS_HPP
