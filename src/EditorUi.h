#pragma once

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace editorUi {
inline constexpr std::string_view title = "העורך שלבים של נתנאל ואליסף";

inline sf::String utf8(std::string_view value)
{
    return sf::String::fromUtf8(value.begin(), value.end());
}

// Use SFML 3.1's own bidirectional layout; keep Hebrew in logical order.
inline void placeText(sf::Text& text, float x, float y, float horizontalAnchor)
{
    const auto bounds = text.getLocalBounds();
    text.setPosition({x - bounds.position.x - horizontalAnchor * bounds.size.x, y});
}

inline void roundedBox(sf::RenderTarget& target, float x, float y, float width,
                       float height, float radius, sf::Color fill,
                       sf::Color outline = sf::Color::Transparent)
{
    constexpr std::size_t steps = 8;
    constexpr float quarterTurn = 1.57079632679f;
    radius = std::min({radius, width / 2.f, height / 2.f});
    sf::ConvexShape shape(4 * (steps + 1));
    const std::array<sf::Vector2f, 4> centers{{
        {width - radius, radius}, {width - radius, height - radius},
        {radius, height - radius}, {radius, radius}
    }};
    for (std::size_t corner = 0; corner < centers.size(); ++corner) {
        for (std::size_t i = 0; i <= steps; ++i) {
            const float angle = (static_cast<float>(corner) - 1.f +
                                 static_cast<float>(i) / steps) * quarterTurn;
            shape.setPoint(corner * (steps + 1) + i, centers[corner] +
                           sf::Vector2f{radius * std::cos(angle), radius * std::sin(angle)});
        }
    }
    shape.setPosition({x, y});
    shape.setFillColor(fill);
    if (outline.a != 0) {
        shape.setOutlineColor(outline);
        shape.setOutlineThickness(1.f);
    }
    target.draw(shape);
}
} // namespace editorUi
