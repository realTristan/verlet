#ifndef VERLET_CONSTRAINTS_STICK_HPP
#define VERLET_CONSTRAINTS_STICK_HPP

#include <objects/verlet/ball/ball.hpp>
#include <physics/vector2d.h>

// Keeps two balls at the same distance from each other. Ropes, cloth and soft bodies are
// made of these
class Stick
{
public:
    VerletBall *ball_a;
    VerletBall *ball_b;
    float length;

    // How much of the error is fixed each time, from 0 to 1. Lower is softer
    float stiffness;

    // How far it can stretch before it breaks, relative to its length. 0 is never
    float max_stretch = 0.0f;

    Stick(VerletBall *ball_a, VerletBall *ball_b, float stiffness = 1.0f)
    {
        this->ball_a = ball_a;
        this->ball_b = ball_b;
        this->stiffness = stiffness;
        this->length = this->get_distance();
    }

    bool has_ball(const VerletBall *ball) const
    {
        return this->ball_a == ball || this->ball_b == ball;
    }

    // Get the distance between the balls right now
    float get_distance() const
    {
        return (this->ball_b->current_position - this->ball_a->current_position).magnitude();
    }

    // Check if the stick has been stretched too far
    bool is_broken() const
    {
        return this->max_stretch > 0.0f && this->get_distance() > this->length * this->max_stretch;
    }

    // Move the balls closer to the right distance. One stick changes the ones next to it,
    // so this has to be called a few times for every stick
    void solve()
    {
        Vec2D<float> offset = this->ball_b->current_position - this->ball_a->current_position;
        float distance = offset.magnitude();

        // There is no direction to push them in
        if (distance == 0.0f)
        {
            return;
        }

        float error = (distance - this->length) / distance;
        Vec2D<float> correction = offset * (error * this->stiffness);

        this->ball_a->current_position += correction * this->ball_a->get_push_share(this->ball_b);
        this->ball_b->current_position -= correction * this->ball_b->get_push_share(this->ball_a);
    }
};

#endif // VERLET_CONSTRAINTS_STICK_HPP
