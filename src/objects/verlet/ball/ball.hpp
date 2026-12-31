#ifndef VERLET_BALL_HPP
#define VERLET_BALL_HPP

#include <objects/verlet/object.hpp>
#include <objects/verlet/grid.hpp>
#include <physics/constants.h>
#include <physics/vector2d.h>
#include <SFML/Graphics.hpp>
#include <utils/colors.hpp>
#include <vector>

class VerletBall : public VerletObject
{
public:
    float radius;
    int point_count;

    Cell<VerletBall> *grid_cell = nullptr;

    // Initialize the verlet object
    VerletBall(Vec2D<float> position,
               float radius,
               float outline_width = 1.0f,
               Color fill_color = WHITE,
               Color outline_color = WHITE,
               int point_count = 128)
        : VerletObject(position, outline_width, fill_color, outline_color)
    {
        this->radius = radius;
        this->point_count = point_count;
    }

    // Set the grid cell
    void set_grid_cell(Cell<VerletBall> *grid_cell)
    {
        this->grid_cell = grid_cell;
    }

    // Get the grid cell
    Cell<VerletBall> *get_grid_cell()
    {
        return this->grid_cell;
    }

    // Draw the object. The position is the center of the ball
    void draw(sf::RenderWindow *window)
    {
        sf::CircleShape circle(this->radius);
        circle.setOrigin(this->radius, this->radius);
        circle.setPosition(this->current_position.x, this->current_position.y);
        circle.setFillColor(Colors::to_sf(this->fill_color));
        circle.setOutlineColor(Colors::to_sf(this->outline_color));
        circle.setOutlineThickness(this->outline_width);
        circle.setPointCount(this->point_count);
        window->draw(circle);
    }

    // Handle collisions with other objects. Returns true if they were touching
    bool handle_collision(VerletBall *other_ball)
    {
        // A ball can't collide with itself
        if (this == other_ball)
        {
            return false;
        }

        // Calculate the distance between the balls
        Vec2D<float> dist = this->current_position - other_ball->current_position;

        // Most balls don't touch, so compare the squares before using sqrt
        float rad_sum = this->radius + other_ball->radius;
        float squared = dist.x * dist.x + dist.y * dist.y;

        if (squared < rad_sum * rad_sum)
        {
            // Get the direction to push the balls in. If they are on the exact same
            // spot there is no direction, so push them apart sideways
            float magnitude = sqrt(squared);
            Vec2D<float> overlap = magnitude > 0.0f ? dist / magnitude : Vec2D<float>(1.0f, 0.0f);

            // Update this balls position (move it to the side)
            this->current_position += overlap * 0.5f * (rad_sum - magnitude);

            // Update the other ball's position (move it to the opposite side)
            other_ball->current_position -= overlap * 0.5f * (rad_sum - magnitude);

            return true;
        }

        return false;
    }

    // Check if the ball is colliding with other balls
    void collisions(std::vector<VerletBall *> *balls)
    {
        for (VerletBall *other_ball : *balls)
        {
            // Handle the collision with the other ball
            this->handle_collision(other_ball);
        }
    }

    // Move the ball and handle its collisions, without drawing it. Use this for
    // substeps, then draw the ball once per frame
    void step(std::vector<VerletBall *> *balls)
    {
        this->accelerate(GRAVITY);
        this->update_position();
        this->collisions(balls);
    }

    // Same as step, but only checks the balls in the surrounding grid cells
    void step_with_grid(Grid<VerletBall> *grid)
    {
        this->accelerate(GRAVITY);
        this->update_position();
        grid->put(this);
        grid->find_collisions(this);
    }

    // Update and draw the ball
    void update(sf::RenderWindow *window, std::vector<VerletBall *> *balls)
    {
        this->step(balls);
        this->draw(window);
    }

    // Update and draw the ball, using the grid to find its collisions
    void update_with_grid(sf::RenderWindow *window, Grid<VerletBall> *grid)
    {
        this->step_with_grid(grid);
        this->draw(window);
    }
};

#endif // VERLET_BALL_HPP
