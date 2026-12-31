#ifndef INTERFACE_MENU_HPP
#define INTERFACE_MENU_HPP

#include <interface/components/button_list.hpp>
#include <interface/components/button.hpp>
#include <physics/vector2d.h>
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

class Menu
{
public:
    Button *line_collider_button;
    Button *circle_collider_button;
    Button *rope_button;
    Button *cloth_button;
    Button *soft_body_button;

    Menu()
    {
        this->line_collider_button = this->create_button("Line Collider", 0);
        this->circle_collider_button = this->create_button("Circle Collider", 1);
        this->rope_button = this->create_button("Rope", 2);
        this->cloth_button = this->create_button("Cloth", 3);
        this->soft_body_button = this->create_button("Soft Body", 4);
    }

    // The menu owns its buttons, so it can't be copied
    Menu(const Menu &) = delete;
    Menu &operator=(const Menu &) = delete;

    ~Menu()
    {
        for (Button *button : this->get_buttons())
        {
            delete button;
        }
    }

    // Draw the menu
    void draw(sf::RenderWindow *window)
    {
        for (Button *button : this->get_buttons())
        {
            button->draw(window);
        }
    }

    // Check if the mouse is over any of the buttons
    bool is_hovered(sf::RenderWindow *window)
    {
        for (Button *button : this->get_buttons())
        {
            if (button->is_hovered(window))
            {
                return true;
            }
        }

        return false;
    }

private:
    static constexpr int MARGIN = 10;
    static constexpr int BUTTON_WIDTH = 105;
    static constexpr int BUTTON_HEIGHT = 35;
    static constexpr int BUTTON_SPACING = 50; // From the top of one button to the next

    std::vector<Button *> get_buttons()
    {
        return {this->line_collider_button,
                this->circle_collider_button,
                this->rope_button,
                this->cloth_button,
                this->soft_body_button};
    }

    // Create a button. Row 0 is at the top
    Button *create_button(std::string text, int row)
    {
        Vec2D<float> position = Vec2D<float>(MARGIN, MARGIN + row * BUTTON_SPACING);

        return new Button(text, position, BUTTON_WIDTH, BUTTON_HEIGHT, WHITE);
    }
};

#endif // INTERFACE_MENU_HPP
