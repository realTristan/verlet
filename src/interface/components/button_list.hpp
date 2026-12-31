#ifndef INTERFACE_COMPONENTS_BUTTONS_LIST_HPP
#define INTERFACE_COMPONENTS_BUTTONS_LIST_HPP

#include <interface/components/button.hpp>
#include <interface/mouse_input.hpp>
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
    ButtonList(Vec2D<float> position, int button_width, int button_height, Color button_color = WHITE)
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
        int index = 0;

        for (T item : items)
        {
            this->update_button(index, std::to_string(item));
            this->buttons[index]->draw(window);
            index++;
        }

        this->delete_buttons_after(index);
    }

    // Get the items of the buttons that are clicked
    /*
        Example: List of colliders (items) that you can add/remove to the scene

        // Variables
        vector<T> items = ...
        ButtonList<T> bl = ...

        // Clicked indices
        vector<int> indices = bl.get_clicked_indices(window, mouse);

        // Iterate over them
        for (int index : indices)
        {
            items.erase(items.begin() + index); // Remove the item from the list
        }

    */
    std::vector<int> get_clicked_indices(sf::RenderWindow *window, const MouseInput &mouse)
    {
        std::vector<int> clicked_indices;

        for (size_t i = 0; i < this->buttons.size(); i++)
        {
            if (this->buttons[i]->is_clicked(window, mouse))
            {
                clicked_indices.push_back(i);
            }
        }

        return clicked_indices;
    }

private:
    // Set the text of a button. The buttons from the last frame are reused
    void update_button(int index, std::string text)
    {
        if (index < (int)this->buttons.size())
        {
            this->buttons[index]->set_text(text);
        }
        else
        {
            this->buttons.push_back(this->create_button(index, text));
        }
    }

    Button *create_button(int index, std::string text)
    {
        float y = this->position.y + index * this->button_height;
        Vec2D<float> position = Vec2D<float>(this->position.x, y);

        return new Button(text, position, this->button_width, this->button_height, this->button_color);
    }

    // Delete the buttons of the items that were removed
    void delete_buttons_after(int count)
    {
        while ((int)this->buttons.size() > count)
        {
            delete this->buttons.back();
            this->buttons.pop_back();
        }
    }
};

#endif // INTERFACE_COMPONENTS_BUTTONS_LIST_HPP
