#ifndef TESTING_LINE_HPP
#define TESTING_LINE_HPP

#include <physics/vector2d.h>
#include <objects/line.hpp>
#include <testing/scene.hpp>

// Line Testing Class
class LineTesting
{
public:
    static void start()
    {
        Scene scene;
        Line line(LINE_POSITION, LINE_LENGTH, LINE_ANGLE, LINE_WIDTH);

        auto draw_frame = [&]()
        {
            Utils::draw_background(&scene.window);
            line.draw(&scene.window);
        };

        scene.run(draw_frame);
    }

private:
    static inline const Vec2D<float> LINE_POSITION = Vec2D<float>(200.0f, 250.0f);
    static constexpr float LINE_LENGTH = 150.0f;
    static constexpr float LINE_ANGLE = 15.0f;
    static constexpr int LINE_WIDTH = 5;
};

#endif // TESTING_LINE_HPP
