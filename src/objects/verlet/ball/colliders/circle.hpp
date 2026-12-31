#ifndef VERLET_BALL_COLLIDERS_CIRCLE_HPP
#define VERLET_BALL_COLLIDERS_CIRCLE_HPP

#include <objects/verlet/ball/ball.hpp>
#include <SFML/Graphics.hpp>
#include <utils/colors.hpp>

class CircleCollider
{
public:
    Vec2D<float> position;
    Vec2D<float> scale;

    int point_count;
    float outline_width;
    float radius;

    Color fill_color;
    Color outline_color;

    bool outside_collision;
    bool inside_collision;

    CircleCollider(Vec2D<float> position,
                   float radius,
                   float outline_width = 1.0f,
                   Color fill_color = TRANSPARENT,
                   Color outline_color = WHITE,
                   bool outside_collision = true,
                   bool inside_collision = true,
                   int point_count = 128)
    {
        this->position = position;

        this->radius = radius;
        this->outline_width = outline_width;
        this->point_count = point_count;

        this->fill_color = fill_color;
        this->outline_color = outline_color;

        this->outside_collision = outside_collision;
        this->inside_collision = inside_collision;
        this->outline_width = outline_width;

        this->scale = Vec2D<float>(1.0f, 1.0f);
    }

    // Set the radius
    void set_radius(float radius)
    {
        this->radius = radius;
    }

    // Set the position
    void set_position(Vec2D<float> position)
    {
        this->position = position;
    }

    // Set the color
    void set_outline_color(Color color)
    {
        this->outline_color = color;
    }

    // Set the fill color
    void set_fill_color(Color color)
    {
        this->fill_color = color;
    }

    // Set the width
    void set_outline_width(float outline_width)
    {
        this->outline_width = outline_width;
    }

    // Enable inside collision
    void enable_inside_collision()
    {
        this->inside_collision = true;
    }

    // Disable inside collision
    void disable_inside_collision()
    {
        this->inside_collision = false;
    }

    // Enable outside collision
    void enable_outside_collision()
    {
        this->outside_collision = true;
    }

    // Disable outside collision
    void disable_outside_collision()
    {
        this->outside_collision = false;
    }

    // Draw the Collider
    void draw(sf::RenderWindow *window)
    {
        sf::CircleShape circle(this->radius);
        circle.setOrigin(this->radius, this->radius);
        circle.setScale(this->scale.x, this->scale.y);
        circle.setPosition(this->position.x, this->position.y);
        circle.setFillColor(Colors::to_sf(this->fill_color));
        circle.setOutlineColor(Colors::to_sf(this->outline_color));
        circle.setOutlineThickness(this->outline_width);
        circle.setPointCount(this->point_count);
        window->draw(circle);
    }

    // Apply the Collider
    void apply(VerletBall *ball)
    {
        // The small number is so that a ball in the exact center isn't divided by zero
        Vec2D<float> offset = ball->current_position - this->position;
        float distance = offset.magnitude() + 1.0e-9f;
        Vec2D<float> direction = offset / distance;

        if (this->is_touching_inside(ball, distance))
        {
            ball->current_position += direction * (this->get_inside_limit(ball) - distance);
        }
        else if (this->is_touching_outside(ball, distance))
        {
            // Push the ball further than it has to be, so that it bounces
            float target = this->get_outside_limit(ball) + ball->radius;
            ball->current_position += direction * 0.5f * (target - distance);
        }
    }

private:
    // Get how far away from the center a ball can be, when it's inside of the circle
    float get_inside_limit(VerletBall *ball)
    {
        return this->radius - ball->radius - this->outline_width;
    }

    // Get how close to the center a ball can be, when it's outside of the circle
    float get_outside_limit(VerletBall *ball)
    {
        return ball->radius + this->radius + this->outline_width;
    }

    // Check if the ball is touching the circle from the inside. If balls can't be on the
    // outside, then they always belong on the inside
    bool is_touching_inside(VerletBall *ball, float distance)
    {
        bool belongs_inside = !this->outside_collision || distance < this->radius;

        return this->inside_collision && belongs_inside && distance >= this->get_inside_limit(ball);
    }

    // Check if the ball is touching the circle from the outside. If balls can't be on the
    // inside, then they always belong on the outside
    bool is_touching_outside(VerletBall *ball, float distance)
    {
        bool belongs_outside = !this->inside_collision || distance > this->radius;

        return this->outside_collision && belongs_outside && distance <= this->get_outside_limit(ball);
    }
};

#endif // VERLET_BALL_COLLIDERS_CIRCLE_HPP
