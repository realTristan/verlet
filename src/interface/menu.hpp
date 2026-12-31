#ifndef INTERFACE_MENU_HPP
#define INTERFACE_MENU_HPP

#include <interface/components/button_list.hpp>
#include <interface/components/button.hpp>
#include <physics/vector2d.h>
#include <SFML/Graphics.hpp>

class Menu
{
public:
    Button *line_collider_button;
    Button *circle_collider_button;

    Menu() {
        this->line_collider_button = new Button(
            "Line Collider",
            Vec2D<float>(10, 10),
            105,
            35,
            WHITE
        );
        this->circle_collider_button = new Button(
            "Circle Collider",
            Vec2D<float>(10, 60),
            105,
            35,
            WHITE
        );
    }

    // The menu owns its buttons, so it can't be copied
    Menu(const Menu &) = delete;
    Menu &operator=(const Menu &) = delete;

    ~Menu() {
        delete this->line_collider_button;
        delete this->circle_collider_button;
    }

    // Draw the menu
    void draw(sf::RenderWindow *window) {
        this->circle_collider_button->draw(window);
        this->line_collider_button->draw(window);
    }
};

#endif // INTERFACE_MENU_HPP