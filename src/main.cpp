#include <testing/verlet/ball/colliders/circle_closed.hpp>
#include <testing/verlet/ball/colliders/circle_open.hpp>
#include <testing/verlet/ball/colliders/rect_closed.hpp>
#include <testing/verlet/ball/colliders/rect_open.hpp>
#include <testing/verlet/ball/colliders/screen.hpp>
#include <testing/verlet/ball/colliders/line.hpp>
#include <testing/verlet/ball/ball.hpp>
#include <testing/verlet/grid.hpp>
#include <testing/verlet/menu.hpp>
#include <testing/line.hpp>

#include <creations/field_of_circles.hpp>
#include <creations/rotating_ball.hpp>
#include <creations/fluid.hpp>
#include <creations/rope.hpp>
#include <creations/cloth.hpp>
#include <creations/soft_body.hpp>

#include <iostream>
#include <string>

struct Demo
{
    std::string name;
    void (*start)();
};

// The first one is started when there is no name given
static const Demo DEMOS[] = {
    // Creations
    {"circles", FieldOfCirclesCreation::start},
    {"fluid", FluidCreation::start},
    {"rotating", RotatingBallCreation::start},
    {"rope", RopeCreation::start},
    {"cloth", ClothCreation::start},
    {"soft-body", SoftBodyCreation::start},

    // Testing
    {"line", LineTesting::start},
    {"ball", VerletBallTesting::start},
    {"open-circle", OpenCircleColliderTesting::start},
    {"closed-circle", ClosedCircleColliderTesting::start},
    {"open-rect", OpenRectColliderTesting::start},
    {"closed-rect", ClosedRectColliderTesting::start},
    {"line-collider", LineColliderTesting::start},
    {"screen-collider", ScreenColliderTesting::start},
    {"menu", MenuTesting::start},
    {"grid", GridTesting::start},
};

// Find a demo by its name. Returns null if there is none
static const Demo *find_demo(const std::string &name)
{
    for (const Demo &demo : DEMOS)
    {
        if (demo.name == name)
        {
            return &demo;
        }
    }

    return nullptr;
}

static void print_unknown_demo(const std::string &name)
{
    std::cerr << "Unknown demo: " << name << std::endl;
    std::cerr << "The demos are:";

    for (const Demo &demo : DEMOS)
    {
        std::cerr << " " << demo.name;
    }

    std::cerr << std::endl;
}

// Run with the name of a demo, e.g. "main fluid"
int main(int argc, char **argv)
{
    std::string name = argc > 1 ? argv[1] : DEMOS[0].name;
    const Demo *demo = find_demo(name);

    if (demo == nullptr)
    {
        print_unknown_demo(name);

        return 1;
    }

    demo->start();

    return 0;
}
