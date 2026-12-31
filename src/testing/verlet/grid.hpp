#ifndef TESTING_VERLET_GRID_HPP
#define TESTING_VERLET_GRID_HPP

#include <objects/verlet/ball/colliders/circle.hpp>
#include <objects/verlet/ball/colliders/line.hpp>
#include <objects/verlet/ball/ball.hpp>
#include <objects/verlet/grid.hpp>
#include <objects/limiter.hpp>
#include <testing/events.hpp>
#include <testing/config.hpp>
#include <testing/utils.hpp>
#include <SFML/Graphics.hpp>
#include <vector>

#define CIRCLE_COLLIDER_POSITION Vec2D<float>(400.0f, 300.0f)
#define CIRCLE_COLLIDER_RADIUS 295.0f
#define CIRCLE_COLLIDER_THICKNESS 2
#define CIRCLE_COLLIDER_COLOR WHITE

#define LINE_COLLIDER_POSITION Vec2D<float>(200.0f, 250.0f)
#define LINE_COLLIDER_LENGTH 150.0f
#define LINE_COLLIDER_ANGLE 60.0f
#define LINE_COLLIDER_WIDTH 2
#define LINE_COLLIDER_COLOR WHITE

#define VERLET_BALL_COUNT 100
#define VERLET_BALL_POSITION Vec2D<float>(200.0f, 200.0f)
#define VERLET_BALL_RADIUS 4.0f
#define VERLET_BALL_ADD_INTERVAL 100 // 100ms
#define VERLET_BALL_OFFSET Vec2D<float>(0.0f, 0.0f)
#define VERLET_BALL_RANDOM_COLOR true

#define GRID_CELL_SIZE 16 // Twice the ball diameter

typedef std::vector<VerletBall *> VerletBallVector;

class GridTesting
{
public:
    static void start()
    {
        // Initialize a new window
        sf::RenderWindow *window =
            new sf::RenderWindow(sf::VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), WINDOW_TITLE);
        window->setFramerateLimit(FPS);

        // Create a new list of colliders
        CircleCollider *circle_collider =
            new CircleCollider(CIRCLE_COLLIDER_POSITION, CIRCLE_COLLIDER_RADIUS, CIRCLE_COLLIDER_THICKNESS);

        circle_collider->set_outline_color(CIRCLE_COLLIDER_COLOR);
        circle_collider->disable_outside_collision();

        LineCollider *line_collider = new LineCollider(LINE_COLLIDER_POSITION,
                                                       LINE_COLLIDER_LENGTH,
                                                       LINE_COLLIDER_ANGLE,
                                                       LINE_COLLIDER_WIDTH,
                                                       LINE_COLLIDER_COLOR);

        // Create a new list of balls
        VerletBallVector balls = VerletBallVector{
            new VerletBall(VERLET_BALL_POSITION, VERLET_BALL_RADIUS),
            new VerletBall(VERLET_BALL_POSITION, VERLET_BALL_RADIUS),
        };

        // Initialize a new grid
        Grid<VerletBall> *grid = new Grid<VerletBall>(WINDOW_WIDTH, WINDOW_HEIGHT, GRID_CELL_SIZE);
        grid->fill(balls);

        // Create a new limiter
        ObjectLimiter *limiter = new ObjectLimiter(VERLET_BALL_COUNT);

        // Window Loop
        while (window->isOpen())
        {
            Events::check_close(window);
            Utils::draw_background(window);

            // Add balls on click
            // Check if mouse button clicked
            if (sf::Mouse::isButtonPressed(sf::Mouse::Left))
            {
                sf::Vector2i mouse_position = sf::Mouse::getPosition(*window);
                Vec2D<float> ball_pos = Vec2D<float>(mouse_position.x, mouse_position.y);
                VerletBall *ball = new VerletBall(ball_pos, VERLET_BALL_RADIUS);
                ball->set_fill_color(Colors::random_color());
                balls.push_back(ball);
                grid->put(ball);
            }

            // Update the limiter
            limiter->update(&balls, grid);

            // Draw the colliders
            circle_collider->draw(window);
            line_collider->draw(window);

            // Update the balls
            for (int i = 0; i < SUBSTEPS; i++)
            {
                for (size_t j = 0; j < balls.size(); j++)
                {
                    // Update the ball
                    balls[j]->step_with_grid(grid);

                    // Apply collisions
                    circle_collider->apply(balls[j]);
                    line_collider->apply(balls[j]);
                }
            }

            // Draw the balls
            Utils::draw_verlet_balls(window, &balls);

            // Update the window
            window->display();
        }

        // Clean up
        delete grid;
        Utils::delete_verlet_balls(&balls);
        delete circle_collider;
        delete line_collider;
        delete limiter;
        delete window;
    }
};

// These are different for every file
#undef CIRCLE_COLLIDER_POSITION
#undef CIRCLE_COLLIDER_RADIUS
#undef CIRCLE_COLLIDER_THICKNESS
#undef CIRCLE_COLLIDER_COLOR
#undef LINE_COLLIDER_POSITION
#undef LINE_COLLIDER_LENGTH
#undef LINE_COLLIDER_ANGLE
#undef LINE_COLLIDER_WIDTH
#undef LINE_COLLIDER_COLOR
#undef VERLET_BALL_COUNT
#undef VERLET_BALL_POSITION
#undef VERLET_BALL_RADIUS
#undef VERLET_BALL_ADD_INTERVAL
#undef VERLET_BALL_OFFSET
#undef VERLET_BALL_RANDOM_COLOR
#undef GRID_CELL_SIZE

#endif // TESTING_VERLET_GRID_HPP
