#ifndef INTERFACE_COMPONENTS_BUTTON_HPP
#define INTERFACE_COMPONENTS_BUTTON_HPP

#include <interface/components/text.hpp>
#include <physics/vector2d.h>
#include <SFML/Graphics.hpp>
#include <utils/colors.hpp>
#include <string>

class Button
{
private:
    std::string text;
    Vec2D<float> position;
    int width;
    int height;
    Color color = WHITE;
    bool mouse_was_down = false;

public:
    Button()
    {
        this->text = "";
        this->position = Vec2D<float>(0.0f, 0.0f);
        this->width = 0;
        this->height = 0;
    }

    Button(std::string text, Vec2D<float> position, int width, int height, Color color = WHITE)
    {
        this->text = text;
        this->position = position;
        this->width = width;
        this->height = height;
        this->color = color;
    }

    // Draw the button
    void draw(sf::RenderWindow *window)
    {
        window->draw(this->create_shape());
        window->draw(this->create_label());
    }

    // Set the text
    void set_text(std::string text)
    {
        this->text = text;
    }

    // Check if the button is clicked. This is only true once per click no matter how
    // long the mouse is held down, so call it exactly once per frame
    bool is_clicked(sf::RenderWindow *window)
    {
        // Only count the frame that the mouse went down in
        bool mouse_down = sf::Mouse::isButtonPressed(sf::Mouse::Left);
        bool just_pressed = mouse_down && !this->mouse_was_down;
        this->mouse_was_down = mouse_down;

        return just_pressed && this->is_hovered(window);
    }

    // Set the color
    void set_color(Color color)
    {
        this->color = color;
    }

    // Check if the mouse is over the button
    bool is_hovered(sf::RenderWindow *window)
    {
        sf::Vector2f mouse_position = window->mapPixelToCoords(sf::Mouse::getPosition(*window));
        sf::Vector2f button_position = sf::Vector2f(this->position.x, this->position.y);
        sf::Vector2f button_size = sf::Vector2f(this->width, this->height);
        sf::FloatRect button_rect = sf::FloatRect(button_position, button_size);

        return button_rect.contains(mouse_position.x, mouse_position.y);
    }

private:
    static constexpr int FONT_SIZE = 12;

    sf::RectangleShape create_shape()
    {
        sf::RectangleShape shape(sf::Vector2f(this->width, this->height));
        shape.setPosition(sf::Vector2f(this->position.x, this->position.y));
        shape.setFillColor(Colors::to_sf(this->color));

        return shape;
    }

    // Create the text, in the center of the button
    sf::Text create_label()
    {
        sf::Text label(this->text, Text::get_font(), FONT_SIZE);
        label.setFillColor(Colors::to_sf(BLACK));

        // Round down to whole pixels, so that the text isn't blurry
        sf::FloatRect bounds = label.getLocalBounds();
        int x = this->position.x + (this->width - bounds.width) / 2.0f - bounds.left;
        int y = this->position.y + (this->height - bounds.height) / 2.0f - bounds.top;
        label.setPosition(x, y);

        return label;
    }
};

#endif // INTERFACE_COMPONENTS_BUTTON_HPP
