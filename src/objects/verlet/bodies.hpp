#ifndef VERLET_BODIES_HPP
#define VERLET_BODIES_HPP

#include <objects/verlet/world.hpp>
#include <physics/vector2d.h>
#include <utils/colors.hpp>
#include <algorithm>
#include <math.h>
#include <vector>

// Some balls that are connected to each other
struct Body
{
    std::vector<VerletBall *> balls;

    // The balls around the outside, in order. This is empty if there is no inside
    std::vector<VerletBall *> outline;

    bool has_ball(const VerletBall *ball) const
    {
        return std::find(this->balls.begin(), this->balls.end(), ball) != this->balls.end();
    }

    // Delete all of the balls and sticks
    void remove_from(World *world)
    {
        for (VerletBall *ball : this->balls)
        {
            world->remove_ball(ball);
        }

        this->balls.clear();
        this->outline.clear();
    }
};

// Builds ropes, cloth and soft bodies out of balls and sticks
class Bodies
{
public:
    // Create a rope that goes from the start to the end. Pin the balls that it hangs from
    static Body create_rope(World *world,
                            Vec2D<float> start,
                            Vec2D<float> end,
                            int ball_count,
                            float ball_radius = 4.0f,
                            Color color = ORANGE)
    {
        Body rope;
        Vec2D<float> spacing = (end - start) / std::max(ball_count - 1, 1);

        for (int i = 0; i < ball_count; i++)
        {
            rope.balls.push_back(world->add_ball(start + spacing * i, ball_radius, color));
        }

        for (int i = 1; i < ball_count; i++)
        {
            world->add_stick(rope.balls[i - 1], rope.balls[i]);
        }

        return rope;
    }

    // Create a cloth that hangs from its top row. It rips when it's pulled too hard
    static Body create_cloth(World *world,
                             Vec2D<float> top_left,
                             int columns,
                             int rows,
                             float spacing,
                             float ball_radius = 2.0f,
                             Color color = CYAN)
    {
        Lattice lattice(world, top_left, columns, rows, spacing, ball_radius, color);

        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; column < columns; column++)
            {
                VerletBall *ball = lattice.at(column, row);
                lattice.connect(ball, column + 1, row, 1.0f, CLOTH_STRETCH);
                lattice.connect(ball, column, row + 1, 1.0f, CLOTH_STRETCH);
            }
        }

        for (int column = 0; column < columns; column += CLOTH_PIN_SPACING)
        {
            lattice.at(column, 0)->is_pinned = true;
        }

        lattice.at(columns - 1, 0)->is_pinned = true;

        return Body{lattice.balls, {}};
    }

    // Create a box that gets squashed when it lands
    static Body create_soft_box(World *world,
                                Vec2D<float> center,
                                float size,
                                float stiffness = 0.005f,
                                float ball_radius = 5.0f,
                                Color color = GREEN)
    {
        int balls_per_side = std::max<int>(size / (ball_radius * 2.0f), 1);
        float half_size = size / 2.0f;
        float spacing = size / balls_per_side;
        std::vector<Vec2D<float>> points;

        // Every side starts at a corner, and stops before the next one
        for (Vec2D<float> direction :
             {Vec2D<float>(1, 0), Vec2D<float>(0, 1), Vec2D<float>(-1, 0), Vec2D<float>(0, -1)})
        {
            Vec2D<float> inwards = Vec2D<float>(-direction.y, direction.x);
            Vec2D<float> corner = center - (direction + inwards) * half_size;

            for (int i = 0; i < balls_per_side; i++)
            {
                points.push_back(corner + direction * (i * spacing));
            }
        }

        return Bodies::create_soft_body(world, points, stiffness, ball_radius, color);
    }

    // Create a circle that gets squashed when it lands
    static Body create_soft_circle(World *world,
                                   Vec2D<float> center,
                                   float radius,
                                   float stiffness = 0.005f,
                                   float ball_radius = 5.0f,
                                   Color color = PINK)
    {
        int ball_count = radius * FULL_TURN / (ball_radius * 2.0f);
        std::vector<Vec2D<float>> points;

        for (int i = 0; i < ball_count; i++)
        {
            float angle = i * FULL_TURN / ball_count;
            points.push_back(center + Vec2D<float>(cos(angle), sin(angle)) * radius);
        }

        return Bodies::create_soft_body(world, points, stiffness, ball_radius, color);
    }

    // Create a soft body with any shape. The points go around the outside, and have to be
    // close enough to each other that nothing can get in between the balls
    static Body create_soft_body(World *world,
                                 const std::vector<Vec2D<float>> &points,
                                 float stiffness,
                                 float ball_radius,
                                 Color color)
    {
        std::vector<VerletBall *> balls;
        int ball_count = points.size();

        for (Vec2D<float> point : points)
        {
            balls.push_back(world->add_ball(point, ball_radius, color));
        }

        for (int i = 0; i < ball_count; i++)
        {
            // The outside barely stretches
            world->add_stick(balls[i], balls[(i + 1) % ball_count]);

            // Every ball holds up all of the others
            for (int j = i + 2; j < ball_count; j++)
            {
                world->add_stick(balls[i], balls[j], stiffness);
            }
        }

        return Body{balls, balls};
    }

    // Find the oldest ball that isn't a part of any of the bodies. Returns null if there is
    // none. A ball without sticks can still belong to a cloth that has ripped
    static VerletBall *find_loose_ball(const World &world, const std::vector<const Body *> &bodies)
    {
        for (VerletBall *ball : world.balls)
        {
            auto has_ball = [ball](const Body *body)
            {
                return body->has_ball(ball);
            };

            if (std::none_of(bodies.begin(), bodies.end(), has_ball))
            {
                return ball;
            }
        }

        return nullptr;
    }

private:
    static constexpr float FULL_TURN = 6.2831853f; // Radians

    // How far the cloth can stretch before it rips, relative to its size
    static constexpr float CLOTH_STRETCH = 3.0f;

    // Every how many balls the cloth is pinned
    static constexpr int CLOTH_PIN_SPACING = 6;

    // Rows of balls
    struct Lattice
    {
        World *world;
        std::vector<VerletBall *> balls;
        int columns;
        int rows;

        Lattice(World *world,
                Vec2D<float> top_left,
                int columns,
                int rows,
                float spacing,
                float ball_radius,
                Color color)
        {
            this->world = world;
            this->columns = columns;
            this->rows = rows;

            for (int i = 0; i < columns * rows; i++)
            {
                int column = i % columns;
                int row = i / columns;
                Vec2D<float> offset = Vec2D<float>(column, row) * spacing;
                this->balls.push_back(world->add_ball(top_left + offset, ball_radius, color));
            }
        }

        VerletBall *at(int column, int row) const
        {
            return this->balls[row * this->columns + column];
        }

        // Connect a ball to another one, if there is one in that place
        void connect(VerletBall *ball, int column, int row, float stiffness, float max_stretch = 0.0f)
        {
            if (column >= 0 && column < this->columns && row < this->rows)
            {
                this->world->add_stick(ball, this->at(column, row), stiffness, max_stretch);
            }
        }
    };
};

#endif // VERLET_BODIES_HPP
