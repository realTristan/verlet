#ifndef INTERFACE_MOUSE_HPP
#define INTERFACE_MOUSE_HPP

#include <objects/verlet/world.hpp>
#include <physics/vector2d.h>
#include <SFML/Graphics.hpp>

// Drags balls around with the mouse
class MouseDrag
{
public:
    // Grab the closest ball when the button gets pressed, and let go of it when it's
    // released. Call this once per frame
    void update(sf::RenderWindow *window, World *world, sf::Mouse::Button button)
    {
        bool is_down = sf::Mouse::isButtonPressed(button);
        bool just_pressed = is_down && !this->was_down;
        this->was_down = is_down;

        this->position = MouseDrag::get_position(window);
        this->forget_deleted_ball(world);

        if (just_pressed && MouseDrag::is_inside(window))
        {
            this->grab(world->find_ball(this->position, MAX_GRAB_DISTANCE));
        }
        else if (!is_down)
        {
            this->release();
        }
    }

    // Grab a ball. It's pinned while it's being dragged, so that nothing else can move it
    void grab(VerletBall *ball)
    {
        this->release();
        this->ball = ball;

        if (ball != nullptr)
        {
            this->was_pinned = ball->is_pinned;
            ball->is_pinned = true;
        }
    }

    // Let go of the ball. It keeps its speed, so it can be thrown
    void release()
    {
        if (this->ball != nullptr)
        {
            this->ball->is_pinned = this->was_pinned;
            this->ball = nullptr;
        }
    }

    // Move the ball towards the mouse. Call this after every step
    void pull(const World *world)
    {
        this->forget_deleted_ball(world);

        if (this->ball != nullptr)
        {
            Vec2D<float> offset = this->position - this->ball->current_position;
            this->ball->current_position += offset * PULL_SPEED;
        }
    }

    bool is_dragging() const
    {
        return this->ball != nullptr;
    }

    static Vec2D<float> get_position(sf::RenderWindow *window)
    {
        // The window can be resized, so this isn't always the same as the pixel
        sf::Vector2f position = window->mapPixelToCoords(sf::Mouse::getPosition(*window));

        return Vec2D<float>(position.x, position.y);
    }

    // Check if the mouse is inside of the window
    static bool is_inside(sf::RenderWindow *window)
    {
        sf::Vector2i mouse_position = sf::Mouse::getPosition(*window);
        sf::Vector2u size = window->getSize();

        return sf::IntRect(0, 0, size.x, size.y).contains(mouse_position);
    }

private:
    static constexpr float MAX_GRAB_DISTANCE = 25.0f;

    // How much of the way to the mouse the ball moves per step, from 0 to 1
    static constexpr float PULL_SPEED = 0.25f;

    Vec2D<float> position;
    VerletBall *ball = nullptr;
    bool was_pinned = false;
    bool was_down = false;

    // The ball can get deleted while it's being dragged
    void forget_deleted_ball(const World *world)
    {
        if (this->ball != nullptr && !world->has_ball(this->ball))
        {
            this->ball = nullptr;
        }
    }
};

#endif // INTERFACE_MOUSE_HPP
