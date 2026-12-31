// The physics tests. They need SFML to build, but never open a window

#include "simulation.hpp"

#include <objects/verlet/ball/colliders/line.hpp>
#include <objects/verlet/ball/colliders/screen.hpp>
#include <objects/verlet/rect/rect.hpp>
#include <objects/limiter.hpp>
#include <physics/vector3d.h>
#include <testing/utils.hpp>
#include <algorithm>
#include <iostream>
#include <random>
#include <set>
#include <utility>

static int failures = 0;

#define CHECK(condition)                                                                                     \
    if (!(condition))                                                                                        \
    {                                                                                                        \
        failures++;                                                                                          \
        std::cerr << "FAILED " << __FILE__ << ":" << __LINE__ << ": " #condition "\n";                       \
    }

static bool near(float a, float b, float tolerance = 0.001f)
{
    return fabs(a - b) <= tolerance;
}

static bool near(const Vec2D<float> &a, const Vec2D<float> &b)
{
    return near(a.x, b.x) && near(a.y, b.y);
}

static float dot(const Vec2D<float> &a, const Vec2D<float> &b)
{
    return a.x * b.x + a.y * b.y;
}

static float distance_between(const Vec2D<float> &a, const Vec2D<float> &b)
{
    return (a - b).magnitude();
}

static void test_vectors()
{
    CHECK(near(Vec2D<float>(3.0f, 4.0f).magnitude(), 5.0f));
    CHECK(near(Vec3D<float>(2.0f, 3.0f, 6.0f).magnitude(), 7.0f));
}

static void test_overlapping_balls()
{
    // Overlapping balls get pushed apart evenly
    VerletBall a(Vec2D<float>(0.0f, 0.0f), 5.0f);
    VerletBall b(Vec2D<float>(6.0f, 0.0f), 5.0f);
    CHECK(a.handle_collision(&b));
    CHECK(near(a.current_position.x, -2.0f));
    CHECK(near(b.current_position.x, 8.0f));

    // A ball doesn't push itself
    CHECK(!a.handle_collision(&a));
    CHECK(near(a.current_position.x, -2.0f));
}

static void test_balls_on_the_same_spot()
{
    // They get pushed apart too, instead of staying merged forever
    VerletBall a(Vec2D<float>(50.0f, 50.0f), 5.0f);
    VerletBall b(Vec2D<float>(50.0f, 50.0f), 5.0f);
    a.handle_collision(&b);
    CHECK(near(distance_between(a.current_position, b.current_position), 10.0f));
}

static void test_new_ball()
{
    // A new ball isn't in a grid, and keeps the color that it was given
    VerletBall ball(Vec2D<float>(0.0f, 0.0f), 5.0f, 1.0f, RED, GREEN);
    CHECK(ball.get_grid_cell() == nullptr);
    CHECK(ball.outline_color.r == 0);
    CHECK(ball.outline_color.g == 255);
    CHECK(Colors::to_sf(TRANSPARENT).a == 0);
}

static void test_circle()
{
    const Vec2D<float> CENTER = Vec2D<float>(100.0f, 100.0f);

    // Keep a ball inside. It has to stop before the outline, which is 1 pixel wide
    CircleCollider inside(CENTER, 50.0f);
    inside.disable_outside_collision();
    VerletBall inner_ball(Vec2D<float>(300.0f, 100.0f), 5.0f);
    inside.apply(&inner_ball);
    CHECK(near(inner_ball.current_position, Vec2D<float>(144.0f, 100.0f)));

    // Keep a ball outside
    CircleCollider outside(CENTER, 50.0f);
    outside.disable_inside_collision();
    VerletBall outer_ball(Vec2D<float>(154.0f, 100.0f), 5.0f);
    outside.apply(&outer_ball);
    CHECK(near(outer_ball.current_position, Vec2D<float>(157.5f, 100.0f)));

    // Without any collisions nothing happens
    outside.disable_outside_collision();
    outer_ball.set_position(CENTER);
    outside.apply(&outer_ball);
    CHECK(near(outer_ball.current_position, CENTER));
}

// Shoot a ball at a line. The side is 1 to shoot it from above, or -1 for below. Returns
// false if the ball went through the line
static bool line_stops_ball(float angle, float speed, float side)
{
    const float LENGTH = 100.0f;
    const float START_DISTANCE = 60.0f;
    const int STEPS = 100;

    LineCollider line(Vec2D<float>(200.0f, 200.0f), LENGTH, angle, 2);
    Vec2D<float> direction = (line.end - line.start) / LENGTH;
    Vec2D<float> normal = Vec2D<float>(direction.y, -direction.x) * side;
    Vec2D<float> middle = (line.start + line.end) * 0.5f;
    VerletBall ball(middle + normal * START_DISTANCE, 4.0f);

    for (int i = 0; i < STEPS; i++)
    {
        ball.prev_position = ball.current_position;
        ball.current_position = ball.current_position - normal * speed;
        line.apply(&ball);

        Vec2D<float> offset = ball.current_position - middle;
        bool slid_off = fabs(dot(offset, direction)) > LENGTH / 2.0f;

        if (slid_off)
        {
            return true;
        }

        if (dot(offset, normal) < 0.0f)
        {
            return false;
        }
    }

    return true;
}

static void test_line_end()
{
    // The line has to be as long as its length, at its angle
    Line line(Vec2D<float>(0.0f, 0.0f), 100.0f, 60.0f);
    CHECK(near(distance_between(line.start, line.end), 100.0f));
    CHECK(near(line.end.x, 50.0f));
}

static void test_line_at_every_angle()
{
    for (int angle = -180; angle <= 180; angle += 5)
    {
        for (float speed : {1.0f, 8.0f, 40.0f})
        {
            CHECK(line_stops_ball(angle, speed, 1.0f));
            CHECK(line_stops_ball(angle, speed, -1.0f));
        }
    }
}

static void test_line_without_a_length()
{
    LineCollider point(Vec2D<float>(0.0f, 0.0f), 0.0f, 0.0f);
    VerletBall ball(Vec2D<float>(0.0f, 0.0f), 4.0f);
    point.apply(&ball);
    CHECK(near(ball.current_position, Vec2D<float>(0.0f, 0.0f)));
}

static void test_screen()
{
    ScreenCollider screen(800, 600);

    // Past the right and top edges
    VerletBall ball(Vec2D<float>(900.0f, -50.0f), 10.0f);
    screen.apply(&ball);
    CHECK(near(ball.current_position, Vec2D<float>(790.0f, 10.0f)));

    // Past the left and bottom edges
    ball.set_position(Vec2D<float>(-900.0f, 650.0f));
    screen.apply(&ball);
    CHECK(near(ball.current_position, Vec2D<float>(10.0f, 590.0f)));
}

// Pairs of object ids. The smallest id comes first
typedef std::set<std::pair<int, int>> Pairs;

// An object that only remembers what it was checked against
struct Probe
{
    Vec2D<float> current_position;
    int id;
    Pairs *checked;
    Cell<Probe> *cell = nullptr;

    Probe(Vec2D<float> position, int id, Pairs *checked)
        : current_position(position), id(id), checked(checked)
    {
    }

    void set_grid_cell(Cell<Probe> *cell)
    {
        this->cell = cell;
    }

    Cell<Probe> *get_grid_cell()
    {
        return this->cell;
    }

    bool handle_collision(Probe *other)
    {
        this->checked->insert({std::min(this->id, other->id), std::max(this->id, other->id)});

        return false;
    }
};

static void test_grid_cells()
{
    // 810 and 610 don't divide by 100, so the last column and row are partial
    Grid<VerletBall> grid(810, 610, 100);
    CHECK(grid.columns == 9);
    CHECK(grid.rows == 7);
    CHECK(grid.grid.size() == 63);

    CHECK(grid.get(0, 0)->index == 0);
    CHECK(grid.get(50, 550) != grid.get(550, 50));
    CHECK(grid.get(250, 100)->index == 11);
    CHECK(grid.get(809, 609)->index == 62);

    // Off the grid there are no cells
    CHECK(grid.get(810, 0) == nullptr);
    CHECK(grid.get(0, 610) == nullptr);
    CHECK(grid.get(-1, 0) == nullptr);
}

static void test_moving_in_grid()
{
    Grid<VerletBall> grid(810, 610, 100);
    VerletBall ball(Vec2D<float>(10.0f, 10.0f), 5.0f);

    // Putting it in twice doesn't add it twice
    grid.put(&ball);
    grid.put(&ball);
    CHECK(grid.get(10, 10)->size() == 1);

    // It moves to its new cell
    ball.current_position = Vec2D<float>(500.0f, 500.0f);
    grid.update_cell(grid.get(10, 10));
    CHECK(grid.get(10, 10)->size() == 0);
    CHECK(grid.get(500, 500)->at(0) == &ball);

    // It can be removed, even if it has moved since it was put in
    ball.current_position = Vec2D<float>(-500.0f, 5000.0f);
    grid.deprecate(&ball);
    CHECK(grid.get(500, 500)->size() == 0);
    CHECK(ball.get_grid_cell() == nullptr);

    // Off the grid it belongs to the closest cell
    CHECK(grid.put(&ball) == grid.get(0, 609));
}

// Spread objects over the grid, and also outside of it. They are the same every time
static std::vector<Probe> create_probes(int count, Pairs *checked)
{
    std::mt19937 random(1);
    std::uniform_real_distribution<float> random_x(-100.0f, 900.0f);
    std::uniform_real_distribution<float> random_y(-100.0f, 700.0f);
    std::vector<Probe> probes;

    for (int i = 0; i < count; i++)
    {
        float x = random_x(random);
        float y = random_y(random);
        probes.push_back(Probe(Vec2D<float>(x, y), i, checked));
    }

    return probes;
}

static void put_probes(Grid<Probe> *grid, std::vector<Probe> *probes)
{
    for (Probe &probe : *probes)
    {
        grid->put(&probe);
    }
}

// Find the objects that touch by checking all of them
static Pairs find_touching(const std::vector<Probe> &probes, float diameter)
{
    Pairs touching;

    for (size_t i = 0; i < probes.size(); i++)
    {
        for (size_t j = i + 1; j < probes.size(); j++)
        {
            if (distance_between(probes[i].current_position, probes[j].current_position) < diameter)
            {
                touching.insert({i, j});
            }
        }
    }

    return touching;
}

// Check if the first set has everything that is in the second one
static bool includes(const Pairs &pairs, const Pairs &other)
{
    return std::includes(pairs.begin(), pairs.end(), other.begin(), other.end());
}

static void test_grid_finds_every_collision()
{
    const float DIAMETER = 20.0f;
    const int PROBE_COUNT = 1500;

    // Go over the objects
    Pairs checked_by_object;
    std::vector<Probe> probes = create_probes(PROBE_COUNT, &checked_by_object);
    Grid<Probe> object_grid(790, 610, DIAMETER);
    put_probes(&object_grid, &probes);

    for (Probe &probe : probes)
    {
        object_grid.find_collisions(&probe);
    }

    // Go over the cells
    Pairs checked_by_cell;
    std::vector<Probe> cell_probes = create_probes(PROBE_COUNT, &checked_by_cell);
    Grid<Probe> cell_grid(790, 610, DIAMETER);
    put_probes(&cell_grid, &cell_probes);

    for (Cell<Probe> *cell : cell_grid.grid)
    {
        cell_grid.find_collisions(cell);
    }

    Pairs touching = find_touching(probes, DIAMETER);
    CHECK(touching.size() > 500);
    CHECK(includes(checked_by_object, touching));
    CHECK(includes(checked_by_cell, touching));
}

static bool has_same_positions(const Simulation &a, const Simulation &b)
{
    for (size_t i = 0; i < a.balls.size(); i++)
    {
        Vec2D<float> position = a.balls[i]->current_position;
        Vec2D<float> other_position = b.balls[i]->current_position;

        if (position.x != other_position.x || position.y != other_position.y)
        {
            return false;
        }
    }

    return true;
}

static void test_grid_gives_the_same_result()
{
    // Checking every ball and using the grid have to give the exact same result
    Simulation slow(400);
    Simulation fast(400);
    bool is_same = true;

    for (int i = 0; i < 1500; i++)
    {
        slow.step(false);
        fast.step_in_order();
        is_same = is_same && has_same_positions(slow, fast);
    }

    CHECK(is_same);
}

static void test_grid_makes_the_same_pile()
{
    // The real grid step doesn't sort the balls, so they end up in slightly different
    // places. The pile that they make has to be the same though
    const int SETTLE_STEPS = 1500;
    const int MEASURE_STEPS = 500;

    Simulation slow(400);
    Simulation fast(400);
    float slow_height = 0.0f;
    float fast_height = 0.0f;
    bool stayed_inside = true;

    for (int i = 0; i < SETTLE_STEPS + MEASURE_STEPS; i++)
    {
        slow.step(false);
        fast.step(true);
        stayed_inside = stayed_inside && fast.all_inside();

        if (i >= SETTLE_STEPS)
        {
            slow_height += slow.average_height() / MEASURE_STEPS;
            fast_height += fast.average_height() / MEASURE_STEPS;
        }
    }

    CHECK(stayed_inside);
    CHECK(near(fast_height, slow_height, 0.02f));
    CHECK(fast.average_overlap() < 0.08f);
}

static void test_spawner_and_limiter()
{
    // The balls aren't added until they are asked for
    std::vector<VerletBall *> balls;
    Utils::auto_add_verlet_balls(&balls, Vec2D<float>(10.0f, 10.0f), 5, 5, 0, Vec2D<float>(2.0f, 0.0f));
    CHECK(balls.empty());

    Utils::spawn_verlet_balls(&balls);
    CHECK(balls.size() == 5);
    CHECK(near(balls[4]->current_position.x, 18.0f));

    // It stops after the last one
    Utils::spawn_verlet_balls(&balls);
    CHECK(balls.size() == 5);

    // The limiter removes one ball at a time, from the grid too
    Grid<VerletBall> grid(100, 100, 20);
    ObjectLimiter limiter(3);
    grid.fill(balls);

    for (int i = 0; i < 3; i++)
    {
        limiter.update(&balls, &grid);
    }

    CHECK(balls.size() == 3);
    CHECK(grid.get(10, 10)->size() == 3);

    grid.reset();
    Utils::delete_verlet_balls(&balls);
    CHECK(balls.empty());
}

int main()
{
    test_vectors();

    test_overlapping_balls();
    test_balls_on_the_same_spot();
    test_new_ball();

    test_circle();
    test_line_end();
    test_line_at_every_angle();
    test_line_without_a_length();
    test_screen();

    test_grid_cells();
    test_moving_in_grid();
    test_grid_finds_every_collision();
    test_grid_gives_the_same_result();
    test_grid_makes_the_same_pile();

    test_spawner_and_limiter();

    bool passed = failures == 0;
    std::cout << (passed ? "All tests passed" : "Some tests failed") << std::endl;

    return passed ? 0 : 1;
}
