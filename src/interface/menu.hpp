#ifndef INTERFACE_MENU_HPP
#define INTERFACE_MENU_HPP

#include <interface/components/button_list.hpp>
#include <interface/components/button.hpp>
#include <physics/vector2d.h>
#include <SFML/Graphics.hpp>
#include <string>

class Menu
{
public:
    Button *line_collider_button;
    Button *circle_collider_button;

    Menu()
    {
        this->line_collider_button = this->create_button("Line Collider", 0);
        this->circle_collider_button = this->create_button("Circle Collider", 1);
    }

    // The menu owns its buttons, so it can't be copied
    Menu(const Menu &) = delete;
    Menu &operator=(const Menu &) = delete;

    ~Menu()
    {
        delete this->line_collider_button;
        delete this->circle_collider_button;
    }

    // Draw the menu
    void draw(sf::RenderWindow *window)
    {
        this->circle_collider_button->draw(window);
        this->line_collider_button->draw(window);
    }

private:
    static constexpr int MARGIN = 10;
    static constexpr int BUTTON_WIDTH = 105;
    static constexpr int BUTTON_HEIGHT = 35;
    static constexpr int BUTTON_SPACING = 50; // From the top of one button to the next

    // Create a button. Row 0 is at the top
    Button *create_button(std::string text, int row)
    {
        Vec2D<float> position = Vec2D<float>(MARGIN, MARGIN + row * BUTTON_SPACING);

        return new Button(text, position, BUTTON_WIDTH, BUTTON_HEIGHT, WHITE);
    }
};

#endif // INTERFACE_MENU_HPP
