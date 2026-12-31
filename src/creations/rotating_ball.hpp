#ifndef CREATIONS_ROTATING_BALL_HPP
#define CREATIONS_ROTATING_BALL_HPP

#include <objects/verlet/ball/colliders/circle.hpp>
#include <objects/verlet/ball/ball.hpp>
#include <physics/vector2d.h>
#include <testing/events.hpp>
#include <testing/config.hpp>
#include <testing/utils.hpp>
#include <SFML/Graphics.hpp>
#include <utils/colors.hpp>
#include <interface/components/text.hpp>
#include <vector>

#define CIRCLE_COLLIDER_POSITION Vec2D<float>(400.0f, 300.0f)
#define CIRCLE_COLLIDER_RADIUS 295.0f
#define CIRCLE_COLLIDER_COLOR WHITE

#define VERLET_BALL_POSITION Vec2D<float>(200.0f, 100.0f)
#define VERLET_BALL_RADIUS 5.0f

#define ROTATION_ACCELERATION 15.0f // Has to be stronger than gravity
#define ROTATION_SPEED 8.0f

#define TEXT_POSITION Vec2D<float>(250.0f, 265.0f)
#define TEXT_SIZE 50

typedef std::vector<VerletBall *> VerletBallVector;

class RotatingBallCreation
{
public:
    static void start()
    {
        // Create the window
        sf::RenderWindow *window = new sf::RenderWindow(
            sf::VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), WINDOW_TITLE);
        window->setFramerateLimit(60);

        // Create the ball
        VerletBallVector balls = VerletBallVector{
            new VerletBall(
                VERLET_BALL_POSITION,
                VERLET_BALL_RADIUS)};

        // Create the open circle collider
        CircleCollider *circle = new CircleCollider(
            CIRCLE_COLLIDER_POSITION,
            CIRCLE_COLLIDER_RADIUS);

        circle->set_outline_color(CIRCLE_COLLIDER_COLOR);
        circle->disable_outside_collision();

        // Create the text
        Text *text = new Text("Rotating Ball", TEXT_POSITION, TEXT_SIZE, WHITE);

        // Game Loop
        while (window->isOpen())
        {
            window->clear(Colors::to_sf(BLACK));
            Events::check_close(window);

            // Draw the text
            text->draw(window);

            // Draw the collider
            circle->draw(window);

            // Update the ball
            for (int i = 0; i < SUBSTEPS; i++)
            {
                for (size_t j = 0; j < balls.size(); j++)
                {
                    // Push the ball along the circle, so that it never stops rotating
                    if (balls[j]->velocity.magnitude() < ROTATION_SPEED)
                    {
                        Vec2D<float> offset = (balls[j]->current_position - circle->position) / circle->radius;
                        balls[j]->accelerate(Vec2D<float>(-offset.y, offset.x) * ROTATION_ACCELERATION);
                    }

                    balls[j]->step(&balls);
                    circle->apply(balls[j]);
                }
            }

            // Draw the ball
            Utils::draw_verlet_balls(window, &balls);

            // Update the display
            window->display();
        }

        // Clean up
        Utils::delete_verlet_balls(&balls);
        delete circle;
        delete text;
        delete window;
    }
};

// These are different for every file
#undef CIRCLE_COLLIDER_POSITION
#undef CIRCLE_COLLIDER_RADIUS
#undef CIRCLE_COLLIDER_COLOR
#undef VERLET_BALL_POSITION
#undef VERLET_BALL_RADIUS
#undef ROTATION_ACCELERATION
#undef ROTATION_SPEED
#undef TEXT_POSITION
#undef TEXT_SIZE

#endif // CREATIONS_ROTATING_BALL_HPP
