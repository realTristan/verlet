#ifndef VERLET_RENDERER_HPP
#define VERLET_RENDERER_HPP

#include <objects/verlet/ball/ball.hpp>
#include <objects/verlet/bodies.hpp>
#include <objects/verlet/constraints/stick.hpp>
#include <physics/vector2d.h>
#include <SFML/Graphics.hpp>
#include <utils/colors.hpp>
#include <algorithm>
#include <vector>

// Draws many objects at once. Every call to window->draw is slow, so this puts all of the
// balls into one of them.
//
// The progress is how far the time is in between the last two steps, from FixedClock
class Renderer
{
public:
    static void draw_balls(sf::RenderTarget *window,
                           const std::vector<VerletBall *> &balls,
                           float progress = 1.0f)
    {
        sf::VertexArray vertices(sf::Quads);

        for (const VerletBall *ball : balls)
        {
            if (Renderer::is_round(*ball))
            {
                Renderer::add_ball(&vertices, *ball, progress);
            }
        }

        window->draw(vertices, &Renderer::get_disc_texture());
        Renderer::draw_special_balls(window, balls);
    }

    static void draw_sticks(sf::RenderTarget *window,
                            const std::vector<Stick> &sticks,
                            Color color = WHITE,
                            float progress = 1.0f)
    {
        sf::VertexArray vertices(sf::Lines);

        for (const Stick &stick : sticks)
        {
            vertices.append(Renderer::create_vertex(*stick.ball_a, color, progress));
            vertices.append(Renderer::create_vertex(*stick.ball_b, color, progress));
        }

        window->draw(vertices);
    }

    // Fill the inside of a soft body
    static void draw_body(sf::RenderTarget *window, const Body &body, Color color, float progress = 1.0f)
    {
        if (body.outline.empty())
        {
            return;
        }

        // Start from the center, so that it also works when the body is dented
        sf::VertexArray vertices(sf::TriangleFan);
        vertices.append(sf::Vertex(Renderer::get_center(body.outline, progress), Colors::to_sf(color)));

        for (const VerletBall *ball : body.outline)
        {
            vertices.append(Renderer::create_vertex(*ball, color, progress));
        }

        vertices.append(Renderer::create_vertex(*body.outline.front(), color, progress));
        window->draw(vertices);
    }

private:
    static constexpr int TEXTURE_SIZE = 128;
    static constexpr int OPAQUE_ALPHA = 255;

    // With fewer points than this the ball is supposed to have corners
    static constexpr int MIN_ROUND_POINTS = 24;

    // Check if the ball can be drawn with a picture of a disc
    static bool is_round(const VerletBall &ball)
    {
        return ball.point_count >= MIN_ROUND_POINTS && ball.fill_color.a == OPAQUE_ALPHA;
    }

    static void draw_special_balls(sf::RenderTarget *window, const std::vector<VerletBall *> &balls)
    {
        for (VerletBall *ball : balls)
        {
            if (!Renderer::is_round(*ball))
            {
                ball->draw(window);
            }
        }
    }

    static sf::Vector2f get_position(const VerletBall &ball, float progress)
    {
        Vec2D<float> movement = ball.current_position - ball.prev_position;
        Vec2D<float> position = ball.prev_position + movement * progress;

        return sf::Vector2f(position.x, position.y);
    }

    static sf::Vector2f get_center(const std::vector<VerletBall *> &balls, float progress)
    {
        sf::Vector2f total;

        for (const VerletBall *ball : balls)
        {
            total += Renderer::get_position(*ball, progress);
        }

        return total / (float)balls.size();
    }

    static sf::Vertex create_vertex(const VerletBall &ball, Color color, float progress)
    {
        return sf::Vertex(Renderer::get_position(ball, progress), Colors::to_sf(color));
    }

    static void add_ball(sf::VertexArray *vertices, const VerletBall &ball, float progress)
    {
        sf::Vector2f position = Renderer::get_position(ball, progress);

        // The outline is a bigger disc behind the ball
        if (ball.outline_width > 0.0f)
        {
            Renderer::add_disc(vertices, position, ball.radius + ball.outline_width, ball.outline_color);
        }

        Renderer::add_disc(vertices, position, ball.radius, ball.fill_color);
    }

    static void add_disc(sf::VertexArray *vertices, sf::Vector2f position, float radius, Color color)
    {
        // Clockwise from the top left
        const sf::Vector2f CORNERS[] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
        const float TEXTURE_LENGTH = TEXTURE_SIZE;
        sf::Vector2f top_left = position - sf::Vector2f(radius, radius);
        sf::Color sf_color = Colors::to_sf(color);

        for (sf::Vector2f corner : CORNERS)
        {
            vertices->append(
                sf::Vertex(top_left + corner * radius * 2.0f, sf_color, corner * TEXTURE_LENGTH));
        }
    }

    // Get a picture of a white disc. It's never deleted, since SFML might already be shut
    // down by the time that static objects are destroyed
    static const sf::Texture &get_disc_texture()
    {
        static const sf::Texture *texture = Renderer::create_disc_texture();

        return *texture;
    }

    static const sf::Texture *create_disc_texture()
    {
        sf::Image image;
        image.create(TEXTURE_SIZE, TEXTURE_SIZE);

        for (int x = 0; x < TEXTURE_SIZE; x++)
        {
            for (int y = 0; y < TEXTURE_SIZE; y++)
            {
                image.setPixel(x, y, Colors::to_sf(Color(255, 255, 255, Renderer::get_disc_alpha(x, y))));
            }
        }

        // The smaller versions of the picture keep small balls smooth
        sf::Texture *texture = new sf::Texture();
        texture->loadFromImage(image);
        texture->setSmooth(true);
        texture->generateMipmap();

        return texture;
    }

    // Get how much of a pixel is inside of the disc. Only the ones on the edge are partial
    static int get_disc_alpha(int x, int y)
    {
        const float RADIUS = TEXTURE_SIZE / 2.0f;
        Vec2D<float> offset = Vec2D<float>(x + 0.5f - RADIUS, y + 0.5f - RADIUS);
        float coverage = std::clamp(RADIUS - offset.magnitude() + 0.5f, 0.0f, 1.0f);

        return coverage * OPAQUE_ALPHA;
    }
};

#endif // VERLET_RENDERER_HPP
