#ifndef INTERFACE_MOUSE_INPUT_HPP
#define INTERFACE_MOUSE_INPUT_HPP

#include <SFML/Graphics.hpp>
#include <array>

// Remembers what the mouse buttons did since the last frame. It uses the events of the window,
// because sf::Mouse::isButtonPressed misses clicks that are shorter than a frame, and also
// counts the ones on other windows
class MouseInput
{
public:
    // Forget the last frame. Call this before handling the new events
    void start_frame()
    {
        this->pressed_buttons.fill(false);
    }

    void handle_event(const sf::Event &event)
    {
        if (event.type == sf::Event::MouseButtonPressed)
        {
            this->pressed_buttons[event.mouseButton.button] = true;
            this->held_buttons[event.mouseButton.button] = true;
        }
        else if (event.type == sf::Event::MouseButtonReleased)
        {
            this->held_buttons[event.mouseButton.button] = false;
        }
        else if (event.type == sf::Event::LostFocus)
        {
            // Another window gets the event when the button goes up
            this->held_buttons.fill(false);
        }
    }

    // Check if a button went down during this frame. This is only true once per click
    bool was_pressed(sf::Mouse::Button button) const
    {
        return this->pressed_buttons[button];
    }

    // Check if a button is held down
    bool is_down(sf::Mouse::Button button) const
    {
        return this->held_buttons[button];
    }

private:
    std::array<bool, sf::Mouse::ButtonCount> pressed_buttons = {};
    std::array<bool, sf::Mouse::ButtonCount> held_buttons = {};
};

#endif // INTERFACE_MOUSE_INPUT_HPP
