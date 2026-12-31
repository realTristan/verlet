#ifndef VERLET_BALL_COLLIDERS_RECT_HPP
#define VERLET_BALL_COLLIDERS_RECT_HPP

#include <objects/verlet/ball/ball.hpp>
#include <physics/vector2d.h>
#include <SFML/Graphics.hpp>
#include <utils/colors.hpp>
#include <algorithm>

// A rectangle that keeps the balls inside or outside of it
class RectCollider
{
public:
    // The top left corner
    Vec2D<float> position;
    Vec2D<float> size;
    float outline_width;

    Color fill_color;
    Color outline_color;

    // If this is true then balls are kept inside, otherwise they are kept outside
    bool is_open;

    RectCollider(Vec2D<float> position,
                 Vec2D<float> size,
                 bool is_open,
                 float outline_width = 1.0f,
                 Color fill_color = TRANSPARENT,
                 Color outline_color = WHITE)
    {
        this->position = position;
        this->size = size;
        this->is_open = is_open;
        this->outline_width = outline_width;
        this->fill_color = fill_color;
        this->outline_color = outline_color;
    }

    // Draw the Collider. The outline is on the inside
    void draw(sf::RenderWindow *window)
    {
        sf::RectangleShape rect(sf::Vector2f(this->size.x, this->size.y));
        rect.setPosition(this->position.x, this->position.y);
        rect.setFillColor(Colors::to_sf(this->fill_color));
        rect.setOutlineColor(Colors::to_sf(this->outline_color));
        rect.setOutlineThickness(-this->outline_width);
        window->draw(rect);
    }

    // Apply the Collider
    void apply(VerletBall *ball)
    {
        if (this->is_open)
        {
            this->keep_inside(ball);
        }
        else
        {
            this->keep_outside(ball);
        }
    }

private:
    void keep_inside(VerletBall *ball)
    {
        float margin = ball->radius + this->outline_width;
        ball->current_position = this->get_closest_point(ball->current_position, margin);
    }

    void keep_outside(VerletBall *ball)
    {
        Vec2D<float> closest = this->get_closest_point(ball->current_position, 0.0f);
        Vec2D<float> offset = ball->current_position - closest;
        float distance = offset.magnitude();

        if (distance >= ball->radius)
        {
            return;
        }

        if (distance > 0.0f)
        {
            ball->current_position = closest + offset / distance * ball->radius;
        }
        else
        {
            this->push_out(ball);
        }
    }

    // Move a ball that is completely inside to the outside, through the closest side
    void push_out(VerletBall *ball)
    {
        Vec2D<float> end = this->position + this->size;
        float left = ball->current_position.x - this->position.x;
        float right = end.x - ball->current_position.x;
        float top = ball->current_position.y - this->position.y;
        float bottom = end.y - ball->current_position.y;
        float closest = std::min({left, right, top, bottom});

        if (closest == top)
        {
            ball->current_position.y = this->position.y - ball->radius;
        }
        else if (closest == left)
        {
            ball->current_position.x = this->position.x - ball->radius;
        }
        else if (closest == right)
        {
            ball->current_position.x = end.x + ball->radius;
        }
        else
        {
            ball->current_position.y = end.y + ball->radius;
        }
    }

    // Get the closest point that is inside of the rectangle, and not in its margin
    Vec2D<float> get_closest_point(Vec2D<float> point, float margin)
    {
        return Vec2D<float>(clamp_to_range(point.x, this->position.x, this->size.x, margin),
                            clamp_to_range(point.y, this->position.y, this->size.y, margin));
    }

    static float clamp_to_range(float value, float start, float length, float margin)
    {
        // A ball that doesn't fit goes to the middle
        float safe_margin = std::min(margin, length / 2.0f);

        return std::clamp(value, start + safe_margin, start + length - safe_margin);
    }
};

#endif // VERLET_BALL_COLLIDERS_RECT_HPP
