#ifndef TESTING_UTILS_HPP
#define TESTING_UTILS_HPP

#include <interface/mouse.hpp>
#include <interface/mouse_input.hpp>
#include <objects/verlet/ball/ball.hpp>
#include <objects/verlet/renderer.hpp>
#include <physics/vector2d.h>
#include <testing/config.hpp>
#include <SFML/Graphics.hpp>
#include <utils/colors.hpp>
#include <utils/fixed_clock.hpp>
#include <utils/time.h>
#include <algorithm>
#include <vector>

typedef std::vector<VerletBall *> VerletBallVector;

// Utils Class
class Utils
{
public:
    // Automatically add balls to the array. They are added by spawn_verlet_balls,
    // which has to be called once per frame
    static void auto_add_verlet_balls(std::vector<VerletBall *> *balls,
                                      Vec2D<float> ball_vector,
                                      int ball_count,
                                      float ball_radius,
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
        spawner.interval = interval / MILLISECONDS_PER_SECOND;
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
            // Don't catch up after a long pause, e.g. when the window was dragged. All of the
            // balls would be in the same spot, and shoot away from each other
            spawner.next_time = std::max(spawner.next_time, now - FixedClock::MAX_FRAME_TIME);

            while (spawner.balls == balls && spawner.is_due(now))
            {
                Vec2D<float> position = spawner.ball_vector + spawner.offset * spawner.added;
                Color color = pick_color(spawner.random_color, spawner.ball_color);
                add_verlet_ball(balls, position, spawner.ball_radius, color);

                spawner.next_time += spawner.interval;
                spawner.added++;
            }
        }
    }

    // Stop adding balls to an array
    static void stop_adding_balls(std::vector<VerletBall *> *balls)
    {
        auto adds_to_balls = [balls](const Spawner &spawner)
        {
            return spawner.balls == balls;
        };

        std::erase_if(spawners(), adds_to_balls);
    }

    // Delete all the balls, and stop adding new ones
    static void delete_verlet_balls(std::vector<VerletBall *> *balls)
    {
        stop_adding_balls(balls);

        for (VerletBall *ball : *balls)
        {
            delete ball;
        }

        balls->clear();
    }

    // Draw all the balls
    static void draw_verlet_balls(sf::RenderWindow *window, std::vector<VerletBall *> *balls)
    {
        Renderer::draw_balls(window, *balls);
    }

    // Add a ball on click, and more of them while the button is held down. Returns null if
    // there is no new ball
    static VerletBall *add_verlet_ball_on_click(sf::RenderWindow *window,
                                                const MouseInput &mouse,
                                                std::vector<VerletBall *> *balls,
                                                float ball_radius,
                                                bool random_color = false,
                                                Color ball_color = CYAN)
    {
        // A click can be so short that the button is already up again
        bool is_clicking = mouse.is_down(sf::Mouse::Left) || mouse.was_pressed(sf::Mouse::Left);

        if (!is_clicking || !MouseDrag::is_inside(window))
        {
            return nullptr;
        }

        Color color = pick_color(random_color, ball_color);

        return add_verlet_ball(balls, MouseDrag::get_position(window), ball_radius, color);
    }

    // Draw the background
    static void draw_background(sf::RenderWindow *window)
    {
        // The lines never change, so only create them once
        static const sf::VertexArray lines = create_background_lines();

        window->clear(Colors::to_sf(BACKGROUND_COLOR));
        window->draw(lines);
    }

private:
    static constexpr double MILLISECONDS_PER_SECOND = 1000.0;

    // Add a filled rectangle to an array of quads
    static void add_rect(sf::VertexArray *vertices, float x, float y, float width, float height, Color color)
    {
        sf::Color sf_color = Colors::to_sf(color);
        vertices->append(sf::Vertex(sf::Vector2f(x, y), sf_color));
        vertices->append(sf::Vertex(sf::Vector2f(x + width, y), sf_color));
        vertices->append(sf::Vertex(sf::Vector2f(x + width, y + height), sf_color));
        vertices->append(sf::Vertex(sf::Vector2f(x, y + height), sf_color));
    }

    // Create the lines between the background squares
    static sf::VertexArray create_background_lines()
    {
        const int LINE_OFFSET = BACKGROUND_SQUARE_SIZE - BACKGROUND_LINE_WIDTH;
        const int LAST_X = WINDOW_WIDTH - BACKGROUND_SQUARE_SIZE;
        const int LAST_Y = WINDOW_HEIGHT - BACKGROUND_SQUARE_SIZE;
        sf::VertexArray lines(sf::Quads);

        for (int x = LINE_OFFSET; x < LAST_X; x += BACKGROUND_SQUARE_SIZE)
        {
            add_rect(&lines, x, 0, BACKGROUND_LINE_WIDTH, WINDOW_HEIGHT, BACKGROUND_LINE_COLOR);
        }

        for (int y = LINE_OFFSET; y < LAST_Y; y += BACKGROUND_SQUARE_SIZE)
        {
            add_rect(&lines, 0, y, WINDOW_WIDTH, BACKGROUND_LINE_WIDTH, BACKGROUND_LINE_COLOR);
        }

        return lines;
    }

    // Pick the color for a new ball
    static Color pick_color(bool random_color, Color ball_color)
    {
        return random_color ? Colors::random_color() : ball_color;
    }

    // Create a ball and add it to the array
    static VerletBall *add_verlet_ball(std::vector<VerletBall *> *balls,
                                       Vec2D<float> position,
                                       float radius,
                                       Color color)
    {
        VerletBall *ball = new VerletBall(position, radius);
        ball->set_fill_color(color);
        balls->push_back(ball);

        return ball;
    }

    // The settings for a group of balls that get added over time
    struct Spawner
    {
        std::vector<VerletBall *> *balls = nullptr;
        Vec2D<float> ball_vector;
        int ball_count = 0;
        float ball_radius = 0.0f;
        double interval = 0.0;
        Vec2D<float> offset;
        bool random_color = false;
        Color ball_color;
        double next_time = 0.0;
        int added = 0;

        // Check if it's time to add the next ball
        bool is_due(double now) const
        {
            return this->added < this->ball_count && this->next_time <= now;
        }
    };

    static std::vector<Spawner> &spawners()
    {
        static std::vector<Spawner> spawners;

        return spawners;
    }
};

#endif // TESTING_UTILS_HPP
