#ifndef OBJECT_LINE_HPP
#define OBJECT_LINE_HPP

#include <physics/vector2d.h>
#include <SFML/Graphics.hpp>
#include <utils/colors.hpp>
#include <iterator>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

class Line
{
public:
    Vec2D<float> start = Vec2D<float>(0.0f, 0.0f);
    Vec2D<float> end = Vec2D<float>(0.0f, 0.0f);
    float length = 0.0f;
    float angle = 0.0f;
    int width = 1;
    Color color = WHITE;

    // Constructor
    Line(Vec2D<float> start, float length, float angle, int width = 1, Color color = WHITE)
    {
        // Set the variables
        this->start = start;
        this->length = length;
        this->angle = angle * M_PI / HALF_TURN;
        this->width = width;
        this->color = color;
        this->end = this->calculate_end();
    }

    // Calculate the end of the line
    Vec2D<float> calculate_end()
    {
        float x = this->start.x + this->length * cos(this->angle);
        float y = this->start.y + this->length * sin(this->angle);

        return Vec2D<float>(x, y);
    }

    // Draw the line
    void draw(sf::RenderWindow *window)
    {
        // Thicken steep lines sideways and flat lines upwards
        Vec2D<float> size = this->end - this->start;
        bool is_steep = fabs(size.y) > fabs(size.x);

        for (int i = 0; i < this->width; i++)
        {
            Vec2D<float> offset = is_steep ? Vec2D<float>(i, 0) : Vec2D<float>(0, -i);
            this->draw_thin_line(window, offset);
        }
    }

private:
    static constexpr float HALF_TURN = 180.0f; // Degrees

    // Draw a line that is one pixel wide
    void draw_thin_line(sf::RenderWindow *window, Vec2D<float> offset)
    {
        sf::Color color = Colors::to_sf(this->color);
        Vec2D<float> from = this->start + offset;
        Vec2D<float> to = this->end + offset;

        sf::Vertex vertices[] = {
            sf::Vertex(sf::Vector2f(from.x, from.y), color),
            sf::Vertex(sf::Vector2f(to.x, to.y), color),
        };

        window->draw(vertices, std::size(vertices), sf::Lines);
    }
};

#endif // OBJECT_LINE_HPP
