#ifndef VERLET_OBJECT_HPP
#define VERLET_OBJECT_HPP

#include <physics/vector2d.h>
#include <utils/colors.hpp>
#include <utils/time.h>
#include <algorithm>

class VerletObject
{
public:
    // The longest time step (in seconds). Without a limit, dragging the window or a slow
    // frame would shoot every object through the colliders
    static constexpr float MAX_TIME_STEP = 0.05f;

    Vec2D<float> current_position;
    Vec2D<float> prev_position;
    Vec2D<float> acceleration;
    Vec2D<float> velocity;

    Color fill_color = WHITE;
    Color outline_color = WHITE;

    double start_time;
    float outline_width;

    VerletObject(Vec2D<float> position,
                 float outline_width = 1.0f,
                 Color fill_color = WHITE,
                 Color outline_color = WHITE)
    {
        this->current_position = position;
        this->prev_position = position;
        this->acceleration = Vec2D<float>();
        this->velocity = Vec2D<float>();
        this->fill_color = fill_color;
        this->outline_color = outline_color;
        this->start_time = Time::now();
        this->outline_width = outline_width;
    }

    // Set the object's position
    void set_position(Vec2D<float> position)
    {
        this->current_position = position;
        this->prev_position = position;
    }

    // Set the object's width
    void set_outline_width(float outline_width)
    {
        this->outline_width = outline_width;
    }

    // Set the object's fill color
    void set_fill_color(Color color)
    {
        this->fill_color = color;
    }

    // Set the object's outline color
    void set_outline_color(Color color)
    {
        this->outline_color = color;
    }

    // Calculate the object's velocity
    Vec2D<float> calculate_velocity()
    {
        return this->current_position - this->prev_position;
    }

    // Perform the verlet integration to calculate the displacement
    Vec2D<float> calculate_displacement(float dt)
    {
        return this->current_position + this->velocity + this->acceleration * dt;
    }

    // Accelerate the object
    void accelerate(Vec2D<float> acceleration)
    {
        this->acceleration += acceleration;
    }

    // Update the object's position
    void update_position()
    {
        // Get the time difference (delta time)
        double now = Time::now();
        float elapsed = now - this->start_time;
        this->start_time = now;

        this->update_position(std::min(elapsed, MAX_TIME_STEP));
    }

    // Update the object's position using a fixed time step
    void update_position(float dt)
    {
        // Update the object's position
        this->velocity = this->calculate_velocity();
        this->prev_position = this->current_position.copy();
        this->current_position = this->calculate_displacement(dt);

        // Reset the acceleration
        this->acceleration.zero();
    }
};

#endif // VERLET_OBJECT_HPP
