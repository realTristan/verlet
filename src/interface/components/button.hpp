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
    Button() {
        this->text = "";
        this->position = Vec2D<float>(0.0f, 0.0f);
        this->width = 0;
        this->height = 0;
    }
    Button(
        std::string text,
        Vec2D<float> position,
        int width,
        int height,
        Color color = WHITE)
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
        // Create the button shape
        sf::RectangleShape button(sf::Vector2f(this->width, this->height));
        button.setPosition(sf::Vector2f(this->position.x, this->position.y));
        button.setFillColor(Colors::to_sf(this->color));

        // Create the button text, in the center of the button
        sf::Text text(this->text, Text::get_font(), 12);
        text.setFillColor(Colors::to_sf(BLACK));
        sf::FloatRect bounds = text.getLocalBounds();
        text.setPosition(
            (int)(this->position.x + (this->width - bounds.width) / 2.0f - bounds.left),
            (int)(this->position.y + (this->height - bounds.height) / 2.0f - bounds.top));

        // Draw the button shape and text
        window->draw(button);
        window->draw(text);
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
        sf::Vector2i mouse_position = sf::Mouse::getPosition(*window);
        sf::Vector2f button_position = sf::Vector2f(this->position.x, this->position.y);
        sf::Vector2f button_size = sf::Vector2f(this->width, this->height);
        sf::FloatRect button_rect = sf::FloatRect(button_position, button_size);

        // Only count the frame that the mouse went down in
        bool mouse_down = sf::Mouse::isButtonPressed(sf::Mouse::Left);
        bool just_pressed = mouse_down && !this->mouse_was_down;
        this->mouse_was_down = mouse_down;
        return just_pressed && button_rect.contains(mouse_position.x, mouse_position.y);
    }
};

#endif // INTERFACE_COMPONENTS_BUTTON_HPP