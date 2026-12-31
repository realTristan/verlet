#ifndef TESTING_EVENTS_HPP
#define TESTING_EVENTS_HPP

#include <interface/mouse_input.hpp>
#include <SFML/Graphics.hpp>

class Events
{
public:
    // Close the window when the user wants to, and remember the clicks. Call this once per frame
    static void handle(sf::RenderWindow *window, MouseInput *mouse)
    {
        sf::Event event;
        mouse->start_frame();

        while (window->pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
            {
                window->close();
            }

            mouse->handle_event(event);
        }
    }
};

#endif
