// The physics tests. They need SFML to build, but never open a window

#include "simulation.hpp"

#include <objects/verlet/ball/colliders/line.hpp>
#include <objects/verlet/ball/colliders/rect.hpp>
#include <objects/verlet/ball/colliders/screen.hpp>
#include <objects/verlet/bodies.hpp>
#include <objects/verlet/renderer.hpp>
#include <objects/verlet/world.hpp>
#include <interface/mouse.hpp>
#include <interface/mouse_input.hpp>
#include <testing/scene.hpp>
#include <testing/utils.hpp>
#include <utils/fixed_clock.hpp>
#include <algorithm>
#include <iostream>
#include <random>
#include <set>
#include <thread>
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

    // Go over the pairs
    Pairs checked_by_pair;
    int pair_count = 0;

    auto add_pair = [&](Probe *a, Probe *b)
    {
        pair_count++;
        checked_by_pair.insert({std::min(a->id, b->id), std::max(a->id, b->id)});
    };

    cell_grid.for_each_pair(add_pair);
    CHECK(pair_count == (int)checked_by_pair.size());

    Pairs touching = find_touching(probes, DIAMETER);
    CHECK(includes(checked_by_pair, touching));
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

// A box with a floor and walls, the size of the demos
static const ScreenCollider BOX = ScreenCollider(800, 600);

static void step_in_box(World *world, int steps)
{
    ScreenCollider box = BOX;

    auto apply_colliders = [&box](VerletBall *ball)
    {
        box.apply(ball);
    };

    for (int i = 0; i < steps; i++)
    {
        world->step(FixedClock::TIME_STEP, apply_colliders);
    }
}

// Get the average speed of the balls, in pixels per step
static float get_average_speed(const World &world)
{
    float total = 0.0f;

    for (VerletBall *ball : world.balls)
    {
        total += distance_between(ball->current_position, ball->prev_position);
    }

    return total / world.balls.size();
}

// Get how far the worst stick is from its length, relative to its length
static float get_worst_error(const World &world)
{
    float worst = 0.0f;

    for (const Stick &stick : world.sticks)
    {
        worst = std::max(worst, std::abs(stick.get_distance() - stick.length) / stick.length);
    }

    return worst;
}

static void test_stick()
{
    VerletBall a(Vec2D<float>(0.0f, 0.0f), 1.0f);
    VerletBall b(Vec2D<float>(10.0f, 0.0f), 1.0f);
    Stick stick(&a, &b);
    CHECK(near(stick.length, 10.0f));

    // Both of the balls move half of the way
    b.current_position = Vec2D<float>(20.0f, 0.0f);
    stick.solve();
    CHECK(near(a.current_position, Vec2D<float>(5.0f, 0.0f)));
    CHECK(near(b.current_position, Vec2D<float>(15.0f, 0.0f)));

    // A pinned ball doesn't move
    a.is_pinned = true;
    b.current_position = Vec2D<float>(5.0f, 2.0f);
    stick.solve();
    CHECK(near(a.current_position, Vec2D<float>(5.0f, 0.0f)));
    CHECK(near(b.current_position, Vec2D<float>(5.0f, 10.0f)));

    // Balls on the same spot can't be pushed apart, but they don't break either
    b.current_position = a.current_position;
    stick.solve();
    CHECK(near(b.current_position, a.current_position));
}

static void test_sticks_converge()
{
    // Pull a chain apart, and see if the sticks get back to the right length
    World world(800, 600);
    Body rope = Bodies::create_rope(&world, Vec2D<float>(100.0f, 100.0f), Vec2D<float>(300.0f, 100.0f), 11);
    rope.balls.back()->current_position = Vec2D<float>(500.0f, 200.0f);
    float last_error = get_worst_error(world);
    CHECK(last_error > 1.0f);

    for (int i = 0; i < 8; i++)
    {
        for (int j = 0; j < 50; j++)
        {
            for (Stick &stick : world.sticks)
            {
                stick.solve();
            }
        }

        CHECK(get_worst_error(world) <= last_error);
        last_error = get_worst_error(world);
    }

    CHECK(last_error < 0.001f);
}

static void test_rope_hangs()
{
    World world(800, 600);
    Body rope = Bodies::create_rope(&world, Vec2D<float>(400.0f, 50.0f), Vec2D<float>(600.0f, 50.0f), 21);
    rope.balls.front()->is_pinned = true;
    step_in_box(&world, 6000);

    // It ends up straight down, and barely stretches
    CHECK(near(rope.balls.front()->current_position, Vec2D<float>(400.0f, 50.0f)));
    CHECK(near(rope.balls.back()->current_position.x, 400.0f, 5.0f));
    CHECK(near(rope.balls.back()->current_position.y, 250.0f, 10.0f));
    CHECK(get_worst_error(world) < 0.1f);
}

static void test_cloth_rips()
{
    World world(800, 600);
    Body cloth = Bodies::create_cloth(&world, Vec2D<float>(200.0f, 50.0f), 20, 15, 12.0f);
    size_t stick_count = world.sticks.size();
    CHECK(stick_count == 19 * 15 + 20 * 14);

    // It holds its own weight
    step_in_box(&world, 1200);
    CHECK(world.sticks.size() == stick_count);

    // It doesn't hold this
    cloth.balls.back()->is_pinned = true;
    cloth.balls.back()->current_position += Vec2D<float>(300.0f, 100.0f);
    step_in_box(&world, 120);
    CHECK(world.sticks.size() < stick_count);
}

static void test_ripped_ball_belongs_to_cloth()
{
    // A ball that was ripped out doesn't have sticks anymore, but the cloth still deletes it
    World world(800, 600);
    Body cloth = Bodies::create_cloth(&world, Vec2D<float>(200.0f, 50.0f), 5, 5, 12.0f);
    VerletBall *loose = world.add_ball(Vec2D<float>(500.0f, 50.0f), 4.0f);
    cloth.balls.back()->is_pinned = true;
    cloth.balls.back()->current_position += Vec2D<float>(500.0f, 400.0f);
    step_in_box(&world, 60);

    auto has_no_sticks = [&world](const VerletBall *ball)
    {
        auto is_connected = [ball](const Stick &stick)
        {
            return stick.has_ball(ball);
        };

        return std::none_of(world.sticks.begin(), world.sticks.end(), is_connected);
    };

    CHECK(std::any_of(cloth.balls.begin(), cloth.balls.end(), has_no_sticks));
    CHECK(Bodies::find_loose_ball(world, {&cloth}) == loose);
    cloth.remove_from(&world);
    CHECK(world.balls.size() == 1);
}

static void test_tiny_bodies()
{
    // These don't have a size to divide by
    World world(800, 600);
    Vec2D<float> position = Vec2D<float>(400.0f, 300.0f);
    CHECK(Bodies::create_rope(&world, position, position, 1).balls.size() == 1);
    CHECK(Bodies::create_soft_box(&world, position, 1.0f).balls.size() == 4);
    CHECK(Bodies::create_soft_circle(&world, position, 1.0f).balls.empty());
    step_in_box(&world, 60);

    for (VerletBall *ball : world.balls)
    {
        CHECK(std::isfinite(ball->current_position.x));
    }
}

static float get_area(const std::vector<VerletBall *> &outline)
{
    float area = 0.0f;

    for (size_t i = 0; i < outline.size(); i++)
    {
        Vec2D<float> a = outline[i]->current_position;
        Vec2D<float> b = outline[(i + 1) % outline.size()]->current_position;
        area += (a.x * b.y - b.x * a.y) / 2.0f;
    }

    return area;
}

static void test_soft_bodies_keep_their_shape()
{
    World world(800, 600);
    Body circle = Bodies::create_soft_circle(&world, Vec2D<float>(200.0f, 200.0f), 50.0f);
    Body box = Bodies::create_soft_box(&world, Vec2D<float>(500.0f, 200.0f), 100.0f);
    float circle_area = get_area(circle.outline);
    float box_area = get_area(box.outline);
    CHECK(near(box_area, 100.0f * 100.0f, 1.0f));

    // They fall on the floor, and aren't squashed flat or turned inside out
    step_in_box(&world, 1200);
    CHECK(get_area(circle.outline) > circle_area * 0.8f);
    CHECK(get_area(circle.outline) < circle_area * 1.2f);
    CHECK(get_area(box.outline) > box_area * 0.8f);
    CHECK(get_area(box.outline) < box_area * 1.2f);
    CHECK(get_average_speed(world) < 0.1f);
}

static Vec2D<float> get_center(const Body &body)
{
    Vec2D<float> total;

    for (VerletBall *ball : body.balls)
    {
        total += ball->current_position;
    }

    return total / body.balls.size();
}

static void test_soft_bodies_collide()
{
    // Drop one on top of another one. It can roll off, but not get inside
    World world(800, 600);
    Body bottom = Bodies::create_soft_box(&world, Vec2D<float>(400.0f, 500.0f), 100.0f);
    Body top = Bodies::create_soft_box(&world, Vec2D<float>(405.0f, 200.0f), 100.0f);

    for (int i = 0; i < 1200; i++)
    {
        step_in_box(&world, 1);
        CHECK(distance_between(get_center(bottom), get_center(top)) > 90.0f);
    }
}

static void add_pile(World *world, int count)
{
    const int COLUMNS = 40;

    for (int i = 0; i < count; i++)
    {
        int column = i % COLUMNS;
        int row = i / COLUMNS;
        Vec2D<float> position = Vec2D<float>(200.0f + column * 10.0f + row % 3, 100.0f + row * 10.0f);
        world->add_ball(position, 4.0f);
    }
}

static void test_pile_is_stable()
{
    World world(800, 600);
    add_pile(&world, 1000);
    step_in_box(&world, 3600);

    // It settles down, instead of gaining energy
    CHECK(get_average_speed(world) < 0.05f);

    // The balls on the bottom aren't squashed by the ones on top
    for (VerletBall *ball : world.balls)
    {
        VerletBall *closest = nullptr;
        float closest_distance = 100.0f;

        for (VerletBall *other : world.balls)
        {
            float distance = distance_between(ball->current_position, other->current_position);

            if (other != ball && distance < closest_distance)
            {
                closest = other;
                closest_distance = distance;
            }
        }

        CHECK(closest == nullptr || closest_distance > 6.5f);
    }
}

// Run a pile and a rope for two seconds. Returns where all of the balls end up
static std::vector<Vec2D<float>> run_at_framerate(int framerate, int *steps)
{
    World world(800, 600);
    FixedClock clock;
    add_pile(&world, 200);
    Bodies::create_rope(&world, Vec2D<float>(300.0f, 50.0f), Vec2D<float>(500.0f, 50.0f), 20);

    // Stop after the same amount of steps, since rounding can move the last one to the
    // next frame
    const int TOTAL_STEPS = 239;
    *steps = 0;

    for (int frame = 0; frame < framerate * 2; frame++)
    {
        int frame_steps = clock.advance(1.0 / framerate);
        step_in_box(&world, std::min(frame_steps, TOTAL_STEPS - *steps));
        *steps = std::min(*steps + frame_steps, TOTAL_STEPS);
    }

    std::vector<Vec2D<float>> positions;

    for (VerletBall *ball : world.balls)
    {
        positions.push_back(ball->current_position);
    }

    return positions;
}

static void test_framerate_does_not_matter()
{
    int expected_steps = 0;
    std::vector<Vec2D<float>> expected = run_at_framerate(60, &expected_steps);

    for (int framerate : {24, 30, 59, 75, 144, 240, 1000})
    {
        int steps = 0;
        std::vector<Vec2D<float>> positions = run_at_framerate(framerate, &steps);
        CHECK(steps == expected_steps);

        for (size_t i = 0; i < positions.size(); i++)
        {
            CHECK(positions[i].x == expected[i].x);
            CHECK(positions[i].y == expected[i].y);
        }
    }
}

static void test_clock()
{
    FixedClock clock;
    CHECK(clock.advance(FixedClock::TIME_STEP * 2.5) == 2);
    CHECK(near(clock.get_progress(), 0.5f));
    CHECK(clock.advance(FixedClock::TIME_STEP * 0.5 + 0.0001) == 1);

    // A long pause doesn't have to be caught up with
    CHECK(clock.advance(100.0) < 10);
}

static void test_removing_balls()
{
    World world(800, 600);
    VerletBall *loose = world.add_ball(Vec2D<float>(100.0f, 100.0f), 5.0f);
    Body rope = Bodies::create_rope(&world, Vec2D<float>(200.0f, 100.0f), Vec2D<float>(300.0f, 100.0f), 5);
    step_in_box(&world, 1);
    CHECK(Bodies::find_loose_ball(world, {&rope}) == loose);

    world.remove_ball(loose);
    CHECK(Bodies::find_loose_ball(world, {&rope}) == nullptr);
    CHECK(!world.has_ball(loose));

    // The sticks go away with their balls
    world.remove_ball(rope.balls[2]);
    CHECK(world.sticks.size() == 2);
    step_in_box(&world, 10);

    world.clear();
    CHECK(world.balls.empty());
    CHECK(world.sticks.empty());
}

static void test_big_balls()
{
    // The grid cells have to grow, or these would fall through each other
    World world(800, 600);
    VerletBall *bottom = world.add_ball(Vec2D<float>(100.0f, 550.0f), 50.0f);
    VerletBall *top = world.add_ball(Vec2D<float>(105.0f, 300.0f), 50.0f);
    step_in_box(&world, 600);
    CHECK(distance_between(bottom->current_position, top->current_position) > 99.0f);
}

static void test_dragging()
{
    World world(800, 600);
    VerletBall *ball = world.add_ball(Vec2D<float>(100.0f, 100.0f), 5.0f);
    CHECK(world.find_ball(Vec2D<float>(110.0f, 100.0f), 20.0f) == ball);
    CHECK(world.find_ball(Vec2D<float>(200.0f, 100.0f), 20.0f) == nullptr);

    // The ball doesn't fall while it's being held
    MouseDrag drag;
    drag.grab(ball);
    CHECK(drag.is_dragging());
    step_in_box(&world, 10);
    CHECK(near(ball->current_position, Vec2D<float>(100.0f, 100.0f)));

    drag.release();
    CHECK(!drag.is_dragging());
    step_in_box(&world, 10);
    CHECK(ball->current_position.y > 100.0f);

    // The ball can get deleted while it's being held
    auto ignore = [](VerletBall *)
    {
    };

    drag.grab(ball);
    world.remove_ball(ball);
    drag.pull(&world, ignore);
    CHECK(!drag.is_dragging());
}

static void test_dragging_into_a_wall()
{
    // The mouse is in the corner, where the ball doesn't fit
    World world(800, 600);
    VerletBall *ball = world.add_ball(Vec2D<float>(100.0f, 100.0f), 20.0f);
    ScreenCollider box = BOX;
    MouseDrag drag;
    drag.grab(ball);

    auto apply_colliders = [&box](VerletBall *ball)
    {
        box.apply(ball);
    };

    for (int i = 0; i < 100; i++)
    {
        step_in_box(&world, 1);
        drag.pull(&world, apply_colliders);
    }

    // It doesn't get shot away from the wall when it's released
    CHECK(near(ball->current_position, Vec2D<float>(20.0f, 20.0f)));
    drag.release();
    step_in_box(&world, 10);
    CHECK(near(ball->current_position.x, 20.0f));
    CHECK(near(ball->current_position.y, 20.0f, 10.0f));
}

// Check that a ball gets out of a collider and stays there, instead of being shot away
static void check_stays_outside(World *world, VerletBall *ball, CircleCollider circle)
{
    const float MAX_SPEED = 5.0f;
    const float LIMIT = circle.radius + ball->radius;
    CHECK(distance_between(ball->current_position, circle.position) >= LIMIT - 0.001f);

    auto apply_colliders = [&circle](VerletBall *ball)
    {
        circle.apply(ball);
    };

    for (int i = 0; i < 10; i++)
    {
        world->step(FixedClock::TIME_STEP, apply_colliders);
        CHECK(ball->calculate_velocity().magnitude() < MAX_SPEED);
    }
}

static void test_clicking_a_filled_circle()
{
    const Vec2D<float> CENTER = Vec2D<float>(200.0f, 400.0f);
    CircleCollider circle = Scene::create_closed_circle(CENTER, 100.0f);

    // The exact center doesn't have a closest side
    for (float height : {0.0f, 20.0f})
    {
        World world(800, 600);
        VerletBall *ball = world.add_ball(CENTER - Vec2D<float>(0.0f, height), 5.0f);
        circle.apply(ball);
        ball->stop();
        check_stays_outside(&world, ball, circle);
    }
}

static void test_dragging_into_a_filled_circle()
{
    // The mouse is in the corner, which is inside of the circle
    CircleCollider circle = Scene::create_closed_circle(Vec2D<float>(10.0f, 10.0f), 100.0f);
    World world(800, 600);
    VerletBall *ball = world.add_ball(Vec2D<float>(150.0f, 10.0f), 5.0f);
    MouseDrag drag;
    drag.grab(ball);

    auto apply_colliders = [&circle](VerletBall *ball)
    {
        circle.apply(ball);
    };

    for (int i = 0; i < 100; i++)
    {
        world.step(FixedClock::TIME_STEP, apply_colliders);
        drag.pull(&world, apply_colliders);
    }

    drag.release();
    check_stays_outside(&world, ball, circle);
}

static void test_push_out_of_overlapping_circles()
{
    // Pushing the ball out of the first circle puts it into the second one, and back
    const float RADIUS = 100.0f;
    CircleCollider left = Scene::create_closed_circle(Vec2D<float>(200.0f, 400.0f), RADIUS);
    CircleCollider right = Scene::create_closed_circle(Vec2D<float>(350.0f, 400.0f), RADIUS);

    auto apply_colliders = [&](VerletBall *ball)
    {
        left.apply(ball);
        right.apply(ball);
    };

    World world(800, 600);
    VerletBall *ball = world.add_ball(Vec2D<float>(280.0f, 390.0f), 5.0f);
    world.push_out(ball, apply_colliders);
    CHECK(distance_between(ball->current_position, left.position) > RADIUS);
    CHECK(distance_between(ball->current_position, right.position) > RADIUS);
}

static sf::Event create_mouse_event(sf::Event::EventType type, sf::Mouse::Button button)
{
    sf::Event event = {};
    event.type = type;
    event.mouseButton.button = button;

    return event;
}

static void test_mouse_input()
{
    MouseInput mouse;
    mouse.handle_event(create_mouse_event(sf::Event::MouseButtonPressed, sf::Mouse::Left));
    CHECK(mouse.was_pressed(sf::Mouse::Left));
    CHECK(mouse.is_down(sf::Mouse::Left));
    CHECK(!mouse.was_pressed(sf::Mouse::Right));

    // Holding it isn't another click
    mouse.start_frame();
    CHECK(!mouse.was_pressed(sf::Mouse::Left));
    CHECK(mouse.is_down(sf::Mouse::Left));

    // A click that is shorter than a frame still counts
    mouse.handle_event(create_mouse_event(sf::Event::MouseButtonPressed, sf::Mouse::Right));
    mouse.handle_event(create_mouse_event(sf::Event::MouseButtonReleased, sf::Mouse::Right));
    CHECK(mouse.was_pressed(sf::Mouse::Right));
    CHECK(!mouse.is_down(sf::Mouse::Right));

    // The button doesn't get stuck when another window is opened
    sf::Event lost_focus = {};
    lost_focus.type = sf::Event::LostFocus;
    mouse.handle_event(lost_focus);
    CHECK(!mouse.is_down(sf::Mouse::Left));
}

static void test_open_rect()
{
    RectCollider rect(Vec2D<float>(100.0f, 100.0f), Vec2D<float>(200.0f, 100.0f), true, 2.0f);
    VerletBall ball(Vec2D<float>(500.0f, 50.0f), 5.0f);
    rect.apply(&ball);
    CHECK(near(ball.current_position, Vec2D<float>(293.0f, 107.0f)));

    // A ball that doesn't fit goes to the middle
    VerletBall big_ball(Vec2D<float>(500.0f, 50.0f), 500.0f);
    rect.apply(&big_ball);
    CHECK(near(big_ball.current_position, Vec2D<float>(200.0f, 150.0f)));
}

static void test_closed_rect()
{
    RectCollider rect(Vec2D<float>(100.0f, 100.0f), Vec2D<float>(200.0f, 100.0f), false);

    // Overlapping the top side
    VerletBall ball(Vec2D<float>(200.0f, 97.0f), 5.0f);
    rect.apply(&ball);
    CHECK(near(ball.current_position, Vec2D<float>(200.0f, 95.0f)));

    // Completely inside, closest to the right
    ball.set_position(Vec2D<float>(290.0f, 150.0f));
    rect.apply(&ball);
    CHECK(near(ball.current_position, Vec2D<float>(305.0f, 150.0f)));

    // Not touching
    ball.set_position(Vec2D<float>(50.0f, 50.0f));
    rect.apply(&ball);
    CHECK(near(ball.current_position, Vec2D<float>(50.0f, 50.0f)));
}

static bool is_color(const sf::Image &image, int x, int y, Color color)
{
    return image.getPixel(x, y) == Colors::to_sf(color);
}

static void test_drawing()
{
#ifdef __linux__
    // SFML crashes when there is no screen
    if (getenv("DISPLAY") == nullptr)
    {
        std::cout << "There is no screen, skipping the drawing tests" << std::endl;

        return;
    }
#endif

    sf::RenderTexture texture;
    CHECK(texture.create(200, 100));
    texture.clear();

    World world(200, 100);
    VerletBall *ball = world.add_ball(Vec2D<float>(50.0f, 50.0f), 20.0f, RED);
    ball->set_outline_width(5.0f);
    ball->set_outline_color(GREEN);

    // This one can't be drawn with the other ones, since it has corners
    VerletBall *square = world.add_ball(Vec2D<float>(150.0f, 50.0f), 20.0f, BLUE);
    square->point_count = 4;

    Renderer::draw_balls(&texture, world.balls);
    texture.display();
    sf::Image image = texture.getTexture().copyToImage();

    CHECK(is_color(image, 50, 50, RED));
    CHECK(is_color(image, 65, 50, RED));
    CHECK(is_color(image, 72, 50, GREEN));
    CHECK(is_color(image, 78, 50, BLACK));
    CHECK(is_color(image, 72, 72, BLACK));
    CHECK(is_color(image, 150, 50, BLUE));
    CHECK(is_color(image, 163, 63, BLACK));
}

static void test_spawner()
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

    // It doesn't catch up after a pause, or all of the balls would be on the same spot
    std::vector<VerletBall *> late_balls;
    Utils::auto_add_verlet_balls(&late_balls, Vec2D<float>(10.0f, 10.0f), 5, 5.0f, 100);
    std::this_thread::sleep_for(std::chrono::milliseconds(350));
    Utils::spawn_verlet_balls(&late_balls);
    CHECK(late_balls.size() == 1);
    Utils::delete_verlet_balls(&late_balls);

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
    test_open_rect();
    test_closed_rect();

    test_stick();
    test_sticks_converge();
    test_rope_hangs();
    test_cloth_rips();
    test_ripped_ball_belongs_to_cloth();
    test_tiny_bodies();
    test_soft_bodies_keep_their_shape();
    test_soft_bodies_collide();

    test_pile_is_stable();
    test_big_balls();
    test_removing_balls();
    test_dragging();
    test_dragging_into_a_wall();
    test_clicking_a_filled_circle();
    test_dragging_into_a_filled_circle();
    test_push_out_of_overlapping_circles();
    test_mouse_input();
    test_clock();
    test_framerate_does_not_matter();

    test_drawing();

    test_grid_cells();
    test_moving_in_grid();
    test_grid_finds_every_collision();
    test_grid_gives_the_same_result();
    test_grid_makes_the_same_pile();

    test_spawner();

    bool passed = failures == 0;
    std::cout << (passed ? "All tests passed" : "Some tests failed") << std::endl;

    return passed ? 0 : 1;
}
