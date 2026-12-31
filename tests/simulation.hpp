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
        : size(Simulation::get_size(ball_count)), circle(Simulation::create_circle(size)),
          grid(size, size, CELL_SIZE)
    {
        this->create_balls(ball_count);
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
        for (VerletBall *ball : this->balls)
        {
            this->move(ball);

            for (VerletBall *other : this->find_nearby(this->grid.put(ball)))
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
            this->move(ball);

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
                float overlap = this->get_overlap(this->balls[i], this->balls[j]);

                if (overlap > 0.0f)
                {
                    total += overlap;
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
        float limit = this->circle.radius + DIAMETER;

        for (VerletBall *ball : this->balls)
        {
            Vec2D<float> offset = ball->current_position - this->circle.position;

            if (offset.magnitude() > limit)
            {
                return false;
            }
        }

        return true;
    }

private:
    static constexpr float DIAMETER = RADIUS * 2.0f;
    static constexpr int CELL_SIZE = RADIUS * 4.0f;
    static constexpr int MIN_SIZE = 600;
    static constexpr float MARGIN = 10.0f;

    static int get_size(int ball_count)
    {
        int needed = sqrt(ball_count) * DIAMETER * 3.0f;

        return std::max(needed, MIN_SIZE);
    }

    static CircleCollider create_circle(int size)
    {
        float center = size / 2.0f;
        CircleCollider circle(Vec2D<float>(center, center), center - MARGIN);
        circle.disable_outside_collision();

        return circle;
    }

    // Create rows of balls that don't touch, but aren't perfectly aligned
    void create_balls(int ball_count)
    {
        const float SPACING = RADIUS * 2.5f;
        Vec2D<float> corner = Vec2D<float>(this->size * 0.2f, this->size * 0.3f);
        int columns = this->size * 0.6f / SPACING;

        for (int i = 0; i < ball_count; i++)
        {
            int column = i % columns;
            int row = i / columns;
            int shift = row % 3;

            float x = corner.x + column * SPACING + shift;
            float y = corner.y + row * SPACING;
            VerletBall *ball = new VerletBall(Vec2D<float>(x, y), RADIUS);

            this->balls.push_back(ball);
            this->indices[ball] = i;
        }
    }

    // Move a ball by its velocity and gravity
    void move(VerletBall *ball)
    {
        ball->accelerate(GRAVITY);
        ball->update_position(TIME_STEP);
    }

    // Get the balls in a cell and the ones around it, in the order that they were made
    std::vector<VerletBall *> find_nearby(Cell<VerletBall> *cell)
    {
        std::vector<VerletBall *> nearby;

        auto add_balls = [&nearby](Cell<VerletBall> *neighbor)
        {
            nearby.insert(nearby.end(), neighbor->objects.begin(), neighbor->objects.end());
        };

        auto is_older = [this](VerletBall *a, VerletBall *b)
        {
            return this->indices[a] < this->indices[b];
        };

        this->grid.for_each_neighbor(cell, add_balls);
        std::sort(nearby.begin(), nearby.end(), is_older);

        return nearby;
    }

    // Get how much two balls overlap. It's negative when they don't touch
    float get_overlap(VerletBall *a, VerletBall *b)
    {
        float distance = (a->current_position - b->current_position).magnitude();

        return 1.0f - distance / DIAMETER;
    }
};

#endif // TESTS_SIMULATION_HPP
