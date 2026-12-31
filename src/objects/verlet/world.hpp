#ifndef VERLET_WORLD_HPP
#define VERLET_WORLD_HPP

#include <objects/verlet/ball/ball.hpp>
#include <objects/verlet/constraints/stick.hpp>
#include <objects/verlet/grid.hpp>
#include <physics/vector2d.h>
#include <utils/colors.hpp>
#include <algorithm>
#include <math.h>
#include <vector>

// Everything that moves: balls, and the sticks in between them. The world owns its balls
class World
{
public:
    std::vector<VerletBall *> balls;
    std::vector<Stick> sticks;

    // How many times the sticks and collisions are solved per step. More is stiffer, and
    // makes piles more stable
    int iterations = 6;

    // How much of its speed a ball loses per step, from 0 to 1. This is what lets a pile
    // of balls come to a rest
    float damping = 0.002f;

    World(int width, int height) : grid(width, height, MIN_CELL_SIZE)
    {
    }

    // The world owns its balls, so it can't be copied
    World(const World &) = delete;
    World &operator=(const World &) = delete;

    ~World()
    {
        this->clear();
    }

    // Add a ball. The balls can also be pushed into the array directly
    VerletBall *add_ball(Vec2D<float> position, float radius, Color color = WHITE)
    {
        VerletBall *ball = new VerletBall(position, radius);
        ball->set_fill_color(color);
        this->balls.push_back(ball);

        return ball;
    }

    // Connect two balls. They stay as far away from each other as they are now
    void add_stick(VerletBall *ball_a, VerletBall *ball_b, float stiffness = 1.0f, float max_stretch = 0.0f)
    {
        Stick stick(ball_a, ball_b, stiffness);
        stick.max_stretch = max_stretch;
        this->sticks.push_back(stick);
    }

    // Delete a ball, and the sticks that are connected to it
    void remove_ball(VerletBall *ball)
    {
        auto is_connected = [ball](const Stick &stick)
        {
            return stick.has_ball(ball);
        };

        std::erase_if(this->sticks, is_connected);
        std::erase(this->balls, ball);
        this->grid.deprecate(ball);
        delete ball;
    }

    // Find the oldest ball that isn't connected to anything. Returns null if there is none
    VerletBall *find_loose_ball() const
    {
        for (VerletBall *ball : this->balls)
        {
            auto is_connected = [ball](const Stick &stick)
            {
                return stick.has_ball(ball);
            };

            if (std::none_of(this->sticks.begin(), this->sticks.end(), is_connected))
            {
                return ball;
            }
        }

        return nullptr;
    }

    // Delete everything
    void clear()
    {
        this->sticks.clear();
        this->grid.reset();

        for (VerletBall *ball : this->balls)
        {
            delete ball;
        }

        this->balls.clear();
    }

    // Check if a ball is still in here
    bool has_ball(const VerletBall *ball) const
    {
        return std::find(this->balls.begin(), this->balls.end(), ball) != this->balls.end();
    }

    // Find the closest ball to a position. Returns null if they are all too far away
    VerletBall *find_ball(Vec2D<float> position, float max_distance) const
    {
        VerletBall *closest = nullptr;
        float closest_distance = max_distance;

        for (VerletBall *ball : this->balls)
        {
            // Measure from the edge of the ball
            float distance = (ball->current_position - position).magnitude() - ball->radius;

            if (distance < closest_distance)
            {
                closest = ball;
                closest_distance = distance;
            }
        }

        return closest;
    }

    // Move everything by one time step. This calls apply_colliders(ball) for every ball
    // that isn't pinned
    template <typename Apply>
    void step(float time_step, Apply apply_colliders)
    {
        this->move_balls(time_step);
        this->update_grid();

        for (int i = 0; i < this->iterations; i++)
        {
            this->solve_sticks();
            this->solve_collisions();
            this->solve_colliders(apply_colliders);
        }

        this->remove_broken_sticks();
    }

    // Same as above, without any colliders
    void step(float time_step)
    {
        auto ignore = [](VerletBall *)
        {
        };

        this->step(time_step, ignore);
    }

private:
    static constexpr int MIN_CELL_SIZE = 10;

    // The size of the grid cells, relative to the diameter of the biggest ball. The balls
    // move a bit while the collisions are solved, so this has to be more than 1
    static constexpr float CELL_SIZE_RATIO = 1.25f;

    Grid<VerletBall> grid;

    void move_balls(float time_step)
    {
        for (VerletBall *ball : this->balls)
        {
            ball->fall(time_step);
            ball->slow_down(this->damping);
        }
    }

    // Put every ball in the right cell
    void update_grid()
    {
        this->fit_cell_size();

        for (VerletBall *ball : this->balls)
        {
            this->grid.put(ball);
        }
    }

    // Make the cells bigger if there is a ball that doesn't fit
    void fit_cell_size()
    {
        float max_radius = 0.0f;

        for (VerletBall *ball : this->balls)
        {
            max_radius = std::max(max_radius, ball->radius);
        }

        int cell_size = ceil(max_radius * 2.0f * CELL_SIZE_RATIO);

        if (cell_size > this->grid.cell_size)
        {
            this->grid.resize(this->grid.width, this->grid.height, cell_size);
        }
    }

    void solve_sticks()
    {
        for (Stick &stick : this->sticks)
        {
            stick.solve();
        }
    }

    void solve_collisions()
    {
        auto collide = [](VerletBall *ball_a, VerletBall *ball_b)
        {
            ball_a->handle_collision(ball_b);
        };

        this->grid.for_each_pair(collide);
    }

    template <typename Apply>
    void solve_colliders(Apply &apply_colliders)
    {
        for (VerletBall *ball : this->balls)
        {
            if (!ball->is_pinned)
            {
                apply_colliders(ball);
            }
        }
    }

    void remove_broken_sticks()
    {
        auto is_broken = [](const Stick &stick)
        {
            return stick.is_broken();
        };

        std::erase_if(this->sticks, is_broken);
    }
};

#endif // VERLET_WORLD_HPP
