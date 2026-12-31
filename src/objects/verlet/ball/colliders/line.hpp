#ifndef VERLET_BALL_COLLIDERS_LINE_HPP
#define VERLET_BALL_COLLIDERS_LINE_HPP

#include <objects/verlet/ball/ball.hpp>
#include <objects/line.hpp>
#include <physics/vector2d.h>

class LineCollider : public Line
{
public:
    float slope_multiplier = 1.0f;
    LineCollider(
        Vec2D<float> start,
        float length,
        float angle,
        int width = 1,
        Color color = WHITE) : Line(start, length, angle, width, color)
    {
    }

    // Set the slope multiplier
    void set_slope_multiplier(float slope_multiplier)
    {
        this->slope_multiplier = slope_multiplier;
    }

    // Apply the Collider
    void apply(VerletBall *ball)
    {
        // Get the direction of the line, going from left to right
        Vec2D<float> direction = this->end - this->start;
        float line_length = direction.magnitude();
        if (line_length == 0.0f)
        {
            return;
        }
        direction /= line_length;
        if (direction.x < 0.0f)
        {
            direction *= -1.0f;
        }

        // The distance to the line, before and after the ball moved. It's positive
        // above the line and negative below it
        Vec2D<float> normal = Vec2D<float>(direction.y, -direction.x);
        float prev_distance = this->dot(ball->prev_position - this->start, normal);
        float distance = this->dot(ball->current_position - this->start, normal);

        // Keep the ball on the side that it came from. The line is drawn upwards, so
        // its width only matters above it
        bool above = prev_distance >= 0.0f;
        float target = above ? ball->radius + this->width : -ball->radius;
        if (above ? distance >= target : distance <= target)
        {
            return;
        }

        // Get the point where the ball reached the line. A fast ball can already be on
        // the other side of it
        Vec2D<float> point = ball->current_position;
        if ((distance >= 0.0f) != above)
        {
            float t = prev_distance / (prev_distance - distance);
            point = ball->prev_position + (ball->current_position - ball->prev_position) * t;
        }

        // If the ball is past the line's bounds
        float start_along = this->dot(this->start, direction);
        float end_along = this->dot(this->end, direction);
        float along = this->dot(point, direction);
        if (along < fmin(start_along, end_along) - ball->radius ||
            along > fmax(start_along, end_along) + ball->radius)
        {
            return;
        }

        // Move the ball back onto the line, then push it down the slope
        ball->current_position += normal * (target - distance);
        if (above && direction.x > 0.0f)
        {
            ball->current_position.x += direction.y * this->slope_multiplier;
        }
    }

private:
    static float dot(const Vec2D<float> &a, const Vec2D<float> &b)
    {
        return a.x * b.x + a.y * b.y;
    }
};

#endif // VERLET_BALL_COLLIDERS_LINE_HPP
