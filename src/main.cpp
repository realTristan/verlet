#include <testing/verlet/ball/colliders/circle_closed.hpp>
#include <testing/verlet/ball/colliders/circle_open.hpp>
#include <testing/verlet/ball/colliders/screen.hpp>
#include <testing/verlet/ball/colliders/line.hpp>
#include <testing/verlet/ball/ball.hpp>
#include <testing/verlet/grid.hpp>
#include <testing/verlet/menu.hpp>
#include <testing/line.hpp>

#include <creations/field_of_circles.hpp>
#include <creations/rotating_ball.hpp>
#include <creations/fluid.hpp>

#include <iostream>
#include <string>

struct Demo
{
    std::string name;
    void (*start)();
};

// Run with the name of a demo, e.g. "main fluid". Without a name, the first one is started
int main(int argc, char **argv)
{
    const Demo demos[] = {///////////////////
                          //   CREATIONS   //
                          ///////////////////
                          {"circles", FieldOfCirclesCreation::start},
                          {"fluid", FluidCreation::start},
                          {"rotating", RotatingBallCreation::start},

                          ///////////////////
                          //    TESTING    //
                          ///////////////////
                          {"line", LineTesting::start},
                          {"ball", VerletBallTesting::start},
                          {"open-circle", OpenCircleColliderTesting::start},
                          {"closed-circle", ClosedCircleColliderTesting::start},
                          {"line-collider", LineColliderTesting::start},
                          {"screen-collider", ScreenColliderTesting::start},
                          {"menu", MenuTesting::start},
                          {"grid", GridTesting::start}};

    std::string name = argc > 1 ? argv[1] : demos[0].name;

    for (const Demo &demo : demos)
    {
        if (demo.name == name)
        {
            demo.start();

            return 0;
        }
    }

    std::cerr << "Unknown demo: " << name << std::endl << "The demos are:";

    for (const Demo &demo : demos)
    {
        std::cerr << " " << demo.name;
    }

    std::cerr << std::endl;

    return 1;
}
