// The physics tests. They need SFML to build, but never open a window

#include "simulation.hpp"

#include <objects/verlet/ball/colliders/line.hpp>
#include <objects/verlet/ball/colliders/screen.hpp>
#include <objects/verlet/rect/rect.hpp>
#include <objects/limiter.hpp>
#include <physics/vector3d.h>
#include <testing/utils.hpp>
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

static void test_vectors()
{
    CHECK(near(Vec2D<float>(3.0f, 4.0f).magnitude(), 5.0f));
    CHECK(near(Vec3D<float>(2.0f, 3.0f, 6.0f).magnitude(), 7.0f));
}

static void test_ball_collision()
{
    // Overlapping balls get pushed apart evenly
    VerletBall a(Vec2D<float>(0.0f, 0.0f), 5.0f), b(Vec2D<float>(6.0f, 0.0f), 5.0f);
    a.handle_collision(&b);
    CHECK(near(a.current_position.x, -2.0f) && near(b.current_position.x, 8.0f));

    // Balls on the exact same spot do too, instead of staying merged forever
    VerletBall c(Vec2D<float>(50.0f, 50.0f), 5.0f), d(Vec2D<float>(50.0f, 50.0f), 5.0f);
    c.handle_collision(&d);
    CHECK(near((c.current_position - d.current_position).magnitude(), 10.0f));

    // A ball doesn't push itself
    a.handle_collision(&a);
    CHECK(near(a.current_position.x, -2.0f));

    // A new ball isn't in a grid, and keeps the color that it was given
    VerletBall e(Vec2D<float>(0.0f, 0.0f), 5.0f, 1.0f, RED, GREEN);
    CHECK(e.get_grid_cell() == nullptr);
    CHECK(e.outline_color.g == 255 && e.outline_color.r == 0);
    CHECK(Colors::to_sf(TRANSPARENT).a == 0);
}

static void test_line()
{
    // The line has to be as long as its length, at its angle
    Line line(Vec2D<float>(0.0f, 0.0f), 100.0f, 60.0f);
    CHECK(near((line.end - line.start).magnitude(), 100.0f));
    CHECK(near(line.end.x, 50.0f));

    // Try every angle, with a ball that is dropped on it from above and from below
    for (int angle = -180; angle <= 180; angle += 5)
    {
        for (float speed : {1.0f, 8.0f, 40.0f})
        {
            for (float side : {1.0f, -1.0f})
            {
                LineCollider collider(Vec2D<float>(200.0f, 200.0f), 100.0f, angle, 2);
                Vec2D<float> direction = (collider.end - collider.start) / 100.0f;
                Vec2D<float> normal = Vec2D<float>(direction.y, -direction.x) * side;
                Vec2D<float> middle = (collider.start + collider.end) * 0.5f;

                VerletBall ball(middle + normal * 60.0f, 4.0f);
                bool stayed = true;

                for (int i = 0; i < 100; i++)
                {
                    Vec2D<float> next = ball.current_position - normal * speed;
                    ball.prev_position = ball.current_position;
                    ball.current_position = next;
                    collider.apply(&ball);

                    // It can slide off the end, but never go through
                    Vec2D<float> offset = ball.current_position - middle;
                    float along = offset.x * direction.x + offset.y * direction.y;
                    float distance = offset.x * normal.x + offset.y * normal.y;

                    if (fabs(along) > 50.0f)
                    {
                        break;
                    }

                    stayed = stayed && distance >= 0.0f;
                }

                CHECK(stayed);
            }
        }
    }

    // A line without a length does nothing
    LineCollider point(Vec2D<float>(0.0f, 0.0f), 0.0f, 0.0f);
    VerletBall ball(Vec2D<float>(0.0f, 0.0f), 4.0f);
    point.apply(&ball);
    CHECK(near(ball.current_position.x, 0.0f) && near(ball.current_position.y, 0.0f));
}

static void test_screen()
{
    ScreenCollider screen(800, 600);
    VerletBall ball(Vec2D<float>(900.0f, -50.0f), 10.0f);
    screen.apply(&ball);
    CHECK(near(ball.current_position.x, 790.0f) && near(ball.current_position.y, 10.0f));
    ball.set_position(Vec2D<float>(-900.0f, 650.0f));
    screen.apply(&ball);
    CHECK(near(ball.current_position.x, 10.0f) && near(ball.current_position.y, 590.0f));
}

// An object that only remembers what it was checked against
struct Probe
{
    Vec2D<float> current_position;
    int id;
    std::set<std::pair<int, int>> *checked;
    Cell<Probe> *cell = nullptr;

    Probe(Vec2D<float> position, int id, std::set<std::pair<int, int>> *checked)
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
    CHECK(grid.columns == 9 && grid.rows == 7 && grid.grid.size() == 63);
    CHECK(grid.get(0, 0)->index == 0);
    CHECK(grid.get(50, 550) != grid.get(550, 50));
    CHECK(grid.get(250, 100)->index == 11);
    CHECK(grid.get(809, 609)->index == 62);
    CHECK(grid.get(810, 0) == nullptr && grid.get(0, 610) == nullptr && grid.get(-1, 0) == nullptr);

    // An object can be moved and removed, even if it has moved since it was put in
    VerletBall ball(Vec2D<float>(10.0f, 10.0f), 5.0f);
    grid.put(&ball);
    grid.put(&ball);
    CHECK(grid.get(10, 10)->size() == 1);
    ball.current_position = Vec2D<float>(500.0f, 500.0f);
    grid.update_cell(grid.get(10, 10));
    CHECK(grid.get(10, 10)->size() == 0 && grid.get(500, 500)->at(0) == &ball);
    ball.current_position = Vec2D<float>(-500.0f, 5000.0f);
    grid.deprecate(&ball);
    CHECK(grid.get(500, 500)->size() == 0 && ball.get_grid_cell() == nullptr);

    // Off the grid it belongs to the closest cell
    CHECK(grid.put(&ball) == grid.get(0, 609));
}

static void test_grid_finds_every_collision()
{
    const float DIAMETER = 20.0f;
    std::mt19937 random(1);
    std::uniform_real_distribution<float> x(-100.0f, 900.0f), y(-100.0f, 700.0f);

    std::set<std::pair<int, int>> by_object, by_cell;
    std::vector<Probe> probes, probes_2;

    for (int i = 0; i < 1500; i++)
    {
        Vec2D<float> position(x(random), y(random));
        probes.push_back(Probe(position, i, &by_object));
        probes_2.push_back(Probe(position, i, &by_cell));
    }

    Grid<Probe> grid(790, 610, DIAMETER), grid_2(790, 610, DIAMETER);

    for (int i = 0; i < 1500; i++)
    {
        grid.put(&probes[i]);
        grid_2.put(&probes_2[i]);
    }

    for (Probe &probe : probes)
    {
        grid.find_collisions(&probe);
    }

    for (Cell<Probe> *cell : grid_2.grid)
    {
        grid_2.find_collisions(cell);
    }

    int collisions = 0, missed = 0;

    for (int i = 0; i < 1500; i++)
    {
        for (int j = i + 1; j < 1500; j++)
        {
            if ((probes[i].current_position - probes[j].current_position).magnitude() < DIAMETER)
            {
                collisions++;
                missed += !by_object.count({i, j}) + !by_cell.count({i, j});
            }
        }
    }

    CHECK(collisions > 500);
    CHECK(missed == 0);
}

static void test_grid_simulation()
{
    // Checking every ball and using the grid have to give the exact same result
    Simulation slow(400), ordered(400), fast(400);
    int different = 0;

    for (int i = 0; i < 1500; i++)
    {
        slow.step(false);
        ordered.step_in_order();

        for (size_t j = 0; j < slow.balls.size(); j++)
        {
            Vec2D<float> a = slow.balls[j]->current_position, b = ordered.balls[j]->current_position;
            different += a.x != b.x || a.y != b.y;
        }
    }

    CHECK(different == 0);

    // The real grid step doesn't sort the balls, so they end up in slightly different
    // places. The pile that they make has to be the same though
    float height = 0.0f, slow_height = 0.0f;
    bool inside = true;

    for (int i = 0; i < 1500; i++)
    {
        fast.step(true);
        inside = inside && fast.all_inside();
    }

    for (int i = 0; i < 500; i++)
    {
        slow.step(false);
        fast.step(true);
        inside = inside && fast.all_inside();
        slow_height += slow.average_height() / 500;
        height += fast.average_height() / 500;
    }

    CHECK(inside);
    CHECK(near(height, slow_height, 0.02f));
    CHECK(fast.average_overlap() < 0.08f);
}

static void test_limiter_and_spawner()
{
    std::vector<VerletBall *> balls;
    Grid<VerletBall> grid(100, 100, 20);
    ObjectLimiter limiter(3);
    Utils::auto_add_verlet_balls(&balls, Vec2D<float>(10.0f, 10.0f), 5, 5, 0, Vec2D<float>(2.0f, 0.0f));
    CHECK(balls.empty());
    Utils::spawn_verlet_balls(&balls);
    CHECK(balls.size() == 5 && near(balls[4]->current_position.x, 18.0f));
    Utils::spawn_verlet_balls(&balls);
    CHECK(balls.size() == 5);

    grid.fill(balls);
    limiter.update(&balls, &grid);
    limiter.update(&balls, &grid);
    limiter.update(&balls, &grid);
    CHECK(balls.size() == 3 && grid.get(10, 10)->size() == 3);

    grid.reset();
    Utils::delete_verlet_balls(&balls);
    CHECK(balls.empty());
}

int main()
{
    test_vectors();
    test_ball_collision();
    test_line();
    test_screen();
    test_grid_cells();
    test_grid_finds_every_collision();
    test_grid_simulation();
    test_limiter_and_spawner();

    std::cout << (failures == 0 ? "All tests passed" : "Some tests failed") << std::endl;

    return failures == 0 ? 0 : 1;
}
