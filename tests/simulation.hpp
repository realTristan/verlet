#ifndef TESTS_SIMULATION_HPP
#define TESTS_SIMULATION_HPP

#include <objects/verlet/ball/colliders/circle.hpp>
#include <objects/verlet/ball/ball.hpp>
#include <objects/verlet/grid.hpp>
#include <algorithm>
#include <unordered_map>
#include <vector>

// The fluid creation without a window: a pile of balls inside of a circle. It uses a
// fixed time step, so every run is the same
class Simulation
{
public:
    static constexpr float RADIUS = 4.0f;
    static constexpr float TIME_STEP = 1.0f / 120.0f;

    // The world has to grow with the ball count, or the balls wouldn't fit
    int size;
    CircleCollider circle;
    Grid<VerletBall> grid;
    std::vector<VerletBall *> balls;
    std::unordered_map<VerletBall *, int> indices;

    Simulation(int ball_count)
        : size(std::max(600, (int)(sqrt(ball_count) * RADIUS * 6))),
          circle(Vec2D<float>(size / 2.0f, size / 2.0f), size / 2.0f - 10.0f), grid(size, size, RADIUS * 4)
    {
        this->circle.disable_outside_collision();

        // Start with rows of balls that don't touch, but aren't perfectly aligned
        int columns = size * 0.6f / (RADIUS * 2.5f);

        for (int i = 0; i < ball_count; i++)
        {
            float x = size * 0.2f + (i % columns) * RADIUS * 2.5f + (i / columns % 3);
            float y = size * 0.3f + (i / columns) * RADIUS * 2.5f;
            this->balls.push_back(new VerletBall(Vec2D<float>(x, y), RADIUS));
        }

        for (int i = 0; i < ball_count; i++)
        {
            this->indices[this->balls[i]] = i;
        }

        this->grid.fill(this->balls);
    }

    ~Simulation()
    {
        this->grid.reset();

        for (VerletBall *ball : this->balls)
        {
            delete ball;
        }
    }

    // Same as step(true), but checks the balls in the order that step(false) does. If the
    // grid doesn't miss any collisions, then the result is the same down to the last bit
    void step_in_order()
    {
        std::vector<VerletBall *> nearby;

        for (VerletBall *ball : this->balls)
        {
            ball->accelerate(GRAVITY);
            ball->update_position(TIME_STEP);
            nearby.clear();
            this->grid.for_each_neighbor(this->grid.put(ball),
                                         [&nearby](Cell<VerletBall> *cell)
            {
                nearby.insert(nearby.end(), cell->objects.begin(), cell->objects.end());
            });

            std::sort(nearby.begin(),
                      nearby.end(),
                      [this](VerletBall *a, VerletBall *b)
            {
                return this->indices[a] < this->indices[b];
            });

            for (VerletBall *other : nearby)
            {
                ball->handle_collision(other);
                this->grid.put(other);
            }

            this->circle.apply(ball);
            this->grid.put(ball);
        }
    }

    // Same as VerletBall::step and step_with_grid, but with a fixed time step
    void step(bool use_grid)
    {
        for (VerletBall *ball : this->balls)
        {
            ball->accelerate(GRAVITY);
            ball->update_position(TIME_STEP);

            if (use_grid)
            {
                this->grid.put(ball);
                this->grid.find_collisions(ball);
            }
            else
            {
                ball->collisions(&this->balls);
            }

            this->circle.apply(ball);
        }
    }

    // Get the average overlap of the balls that touch, relative to their diameter
    float average_overlap()
    {
        float total = 0.0f;
        int touching = 0;

        for (size_t i = 0; i < this->balls.size(); i++)
        {
            for (size_t j = i + 1; j < this->balls.size(); j++)
            {
                float distance =
                    (this->balls[i]->current_position - this->balls[j]->current_position).magnitude();
                if (distance < RADIUS * 2.0f)
                {
                    total += 1.0f - distance / (RADIUS * 2.0f);
                    touching++;
                }
            }
        }

        return touching > 0 ? total / touching : 0.0f;
    }

    // Get the average height of the balls, relative to the size of the world
    float average_height()
    {
        float total = 0.0f;

        for (VerletBall *ball : this->balls)
        {
            total += ball->current_position.y;
        }

        return total / this->balls.size() / this->size;
    }

    // Check if all of the balls are still inside of the circle. The balls push each other
    // around after the circle was applied, so they can be a bit over the edge
    bool all_inside()
    {
        return std::all_of(this->balls.begin(),
                           this->balls.end(),
                           [this](VerletBall *ball)
        {
            return (ball->current_position - this->circle.position).magnitude() <=
                   this->circle.radius + RADIUS * 2.0f;
        });
    }
};

#endif // TESTS_SIMULATION_HPP
