#ifndef VERLET_BALL_COLLIDERS_LINE_HPP
#define VERLET_BALL_COLLIDERS_LINE_HPP

#include <objects/verlet/ball/ball.hpp>
#include <objects/line.hpp>
#include <physics/vector2d.h>

class LineCollider : public Line
{
public:
    float slope_multiplier = 1.0f;

    LineCollider(Vec2D<float> start, float length, float angle, int width = 1, Color color = WHITE)
        : Line(start, length, angle, width, color)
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
        // A line without a length can't be touched
        if (this->start.x == this->end.x && this->start.y == this->end.y)
        {
            return;
        }

        Vec2D<float> direction = this->get_direction();
        Vec2D<float> normal = Vec2D<float>(direction.y, -direction.x);

        // The distance to the line, before and after the ball moved. It's positive
        // above the line and negative below it
        float prev_distance = this->dot(ball->prev_position - this->start, normal);
        float distance = this->dot(ball->current_position - this->start, normal);

        // Keep the ball on the side that it came from
        bool above = prev_distance >= 0.0f;
        float limit = this->get_limit(ball, above);
        bool is_far_enough = above ? distance >= limit : distance <= limit;

        if (is_far_enough || !this->is_next_to_line(ball, direction, prev_distance, distance))
        {
            return;
        }

        // Move the ball back onto the line, then push it down the slope
        ball->current_position += normal * (limit - distance);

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

    // Get the direction of the line, going from left to right
    Vec2D<float> get_direction()
    {
        Vec2D<float> offset = this->end - this->start;
        Vec2D<float> direction = offset / offset.magnitude();

        return direction.x < 0.0f ? direction * -1.0f : direction;
    }

    // Get how close to the line a ball can be. The line is drawn upwards, so its width
    // only matters above it
    float get_limit(VerletBall *ball, bool above)
    {
        return above ? ball->radius + this->width : -ball->radius;
    }

    // Get the point where the ball reached the line
    Vec2D<float> get_contact_point(VerletBall *ball, float prev_distance, float distance)
    {
        bool went_through = (distance >= 0.0f) != (prev_distance >= 0.0f);

        if (!went_through)
        {
            return ball->current_position;
        }

        // The ball is so fast that it's already on the other side, so go back to the line
        Vec2D<float> movement = ball->current_position - ball->prev_position;
        float progress = prev_distance / (prev_distance - distance);

        return ball->prev_position + movement * progress;
    }

    // Check if the ball reached the line itself, instead of going past one of its ends
    bool is_next_to_line(VerletBall *ball, Vec2D<float> direction, float prev_distance, float distance)
    {
        Vec2D<float> point = this->get_contact_point(ball, prev_distance, distance);
        float along = this->dot(point, direction);
        float start_along = this->dot(this->start, direction);
        float end_along = this->dot(this->end, direction);

        float min_along = fmin(start_along, end_along) - ball->radius;
        float max_along = fmax(start_along, end_along) + ball->radius;

        return along >= min_along && along <= max_along;
    }
};

#endif // VERLET_BALL_COLLIDERS_LINE_HPP
