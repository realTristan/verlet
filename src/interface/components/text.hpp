#ifndef INTERFACE_COMPONENTS_TEXT_HPP
#define INTERFACE_COMPONENTS_TEXT_HPP

#include <physics/vector2d.h>
#include <SFML/Graphics.hpp>
#include <utils/colors.hpp>
#include <string>

class Text
{
private:
    std::string text;
    Vec2D<float> position;
    int size;
    Color color = WHITE;

public:
    Text(std::string text, Vec2D<float> position, int size, Color color = WHITE)
    {
        this->text = text;
        this->position = position;
        this->size = size;
        this->color = color;
    }

    // Draw the text
    void draw(sf::RenderWindow *window)
    {
        sf::Text text(this->text, Text::get_font());
        text.setCharacterSize(this->size);
        text.setFillColor(Colors::to_sf(this->color));
        text.setPosition(sf::Vector2f(this->position.x, this->position.y));
        window->draw(text);
    }

    // Get the font. It's only loaded once, and never deleted since SFML might
    // already be shut down by the time that static objects are destroyed
    static const sf::Font &get_font()
    {
        static const sf::Font *font = Text::load_font();

        return *font;
    }

    // Set the text
    void set_text(std::string text)
    {
        this->text = text;
    }

private:
    static const sf::Font *load_font()
    {
        sf::Font *font = new sf::Font();
        font->loadFromFile("assets/fonts/arial.ttf");

        return font;
    }
};

#endif // INTERFACE_COMPONENTS_TEXT_HPP
