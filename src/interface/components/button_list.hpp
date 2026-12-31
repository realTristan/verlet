#ifndef INTERFACE_COMPONENTS_BUTTONS_LIST_HPP
#define INTERFACE_COMPONENTS_BUTTONS_LIST_HPP

#include <interface/components/button.hpp>
#include <physics/vector2d.h>
#include <SFML/Graphics.hpp>
#include <utils/colors.hpp>
#include <string>
#include <vector>

template <typename T>
class ButtonList
{
private:
    typedef std::vector<T> Items;
    Vec2D<float> position;
    int button_width;
    int button_height;
    std::vector<Button *> buttons;
    Color button_color = WHITE;

public:
    ButtonList(
        Vec2D<float> position,
        int button_width,
        int button_height,
        Color button_color = WHITE)
    {
        this->position = position;
        this->button_width = button_width;
        this->button_height = button_height;
        this->button_color = button_color;
    }

    // The list owns its buttons, so it can't be copied
    ButtonList(const ButtonList &) = delete;
    ButtonList &operator=(const ButtonList &) = delete;

    ~ButtonList()
    {
        for (Button *button : this->buttons)
        {
            delete button;
        }
    }

    // Draw the list of buttons
    void draw(sf::RenderWindow *window, Items items)
    {
        int i = 0;
        for (T item : items)
        {
            // Get the button position
            Vec2D<float> position = Vec2D<float>(
                this->position.x, this->position.y + i * this->button_height);

            // Create the button, or reuse the one from the last frame
            std::string text = std::to_string(item);
            if (i < (int)this->buttons.size())
            {
                this->buttons[i]->set_text(text);
            }
            else
            {
                this->buttons.push_back(new Button(
                    text,
                    position,
                    this->button_width,
                    this->button_height,
                    this->button_color));
            }

            // Draw the button
            this->buttons[i]->draw(window);

            // Increment the index
            i++;
        }

        // Delete the buttons of the items that were removed
        while ((int)this->buttons.size() > i)
        {
            delete this->buttons.back();
            this->buttons.pop_back();
        }
    }

    // Get the items of the buttons that are clicked
    /*
        Example: List of colliders (items) that you can add/remove to the scene

        // Variables
        vector<T> items = ...
        ButtonList<T> bl = ...

        // Clicked indices
        vector<int> indices = bl.get_clicked_indices(window);

        // Iterate over them
        for (int index : indices)
        {
            items.erase(items.begin() + index); // Remove the item from the list
        }
    */
    std::vector<int> get_clicked_indices(sf::RenderWindow *window)
    {
        std::vector<int> clicked_indices;
        int i = 0;
        for (Button *button : this->buttons)
        {
            if (button->is_clicked(window))
            {
                clicked_indices.push_back(i);
            }
            i++;
        }
        return clicked_indices;
    }
};

#endif // INTERFACE_COMPONENTS_BUTTONS_LIST_HPP