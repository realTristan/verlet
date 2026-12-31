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

    // A pinned ball never moves by itself. Everything else gets pushed away from it
    bool is_pinned = false;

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
    void draw(sf::RenderTarget *window)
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

        // Most balls don't touch, so compare the squares before using sqrt
        Vec2D<float> offset = this->current_position - other_ball->current_position;
        float touching_distance = this->radius + other_ball->radius;
        float squared_distance = offset.x * offset.x + offset.y * offset.y;

        if (squared_distance >= touching_distance * touching_distance)
        {
            return false;
        }

        this->push_apart(other_ball, offset, sqrt(squared_distance), touching_distance);

        return true;
    }

    // Check if the ball is colliding with other balls
    void collisions(std::vector<VerletBall *> *balls)
    {
        for (VerletBall *other_ball : *balls)
        {
            this->handle_collision(other_ball);
        }
    }

    // Move the ball and handle its collisions, without drawing it. Use this for
    // substeps, then draw the ball once per frame
    void step(std::vector<VerletBall *> *balls)
    {
        this->fall();
        this->collisions(balls);
    }

    // Same as step, but only checks the balls in the surrounding grid cells
    void step_with_grid(Grid<VerletBall> *grid)
    {
        this->fall();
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

    // Move the ball by its velocity and gravity, with a fixed time step
    void fall(float time_step)
    {
        if (this->is_pinned)
        {
            this->stop();

            return;
        }

        this->accelerate(GRAVITY);
        this->update_position(time_step);
    }

    // Lose some speed. The amount is from 0 to 1
    void slow_down(float amount)
    {
        this->current_position -= (this->current_position - this->prev_position) * amount;
    }

    // Lose all of the speed
    void stop()
    {
        this->prev_position = this->current_position;
        this->velocity.zero();
        this->acceleration.zero();
    }

    // Get how much this ball has to move when it's pushed away from another one. They both
    // move half of the way, unless one of them can't move
    float get_push_share(const VerletBall *other_ball) const
    {
        if (this->is_pinned)
        {
            return 0.0f;
        }

        return other_ball->is_pinned ? 1.0f : 0.5f;
    }

private:
    // Move the ball by its velocity and gravity
    void fall()
    {
        this->accelerate(GRAVITY);
        this->update_position();
    }

    // Move two overlapping balls away from each other, until they only just touch
    void push_apart(VerletBall *other_ball, Vec2D<float> offset, float distance, float touching_distance)
    {
        // If the balls are on the exact same spot there is no direction to push them in, so
        // push them apart sideways
        Vec2D<float> direction = distance > 0.0f ? offset / distance : Vec2D<float>(1.0f, 0.0f);
        float overlap = touching_distance - distance;

        this->current_position += direction * this->get_push_share(other_ball) * overlap;
        other_ball->current_position -= direction * other_ball->get_push_share(this) * overlap;
    }
};

#endif // VERLET_BALL_HPP
