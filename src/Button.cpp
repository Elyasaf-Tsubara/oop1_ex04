#include "Button.h"
#include "GameObject.h"

#include <utility>

Button::Button(std::string title, int x, int y, int width, char symbol,
               std::function<void()> action)
    : title_(std::move(title)), x_(x), y_(y), width_(width),
      symbol_(symbol), action_(std::move(action)) {}

bool Button::handleClick(sf::Vector2i point) const
{
    constexpr int height = 39;
    if (point.x < x_ || point.x >= x_ + width_ ||
        point.y < y_ || point.y >= y_ + height) return false;
    action_(); // כל כפתור מבצע את הפעולה שלו
    return true;
}

void Button::draw(sf::RenderTarget& target, const sf::Font& font,
                  const sf::Texture& sprites, char selectedTool) const
{
    const bool selected = symbol_ != '\0' && symbol_ == selectedTool;
    sf::RectangleShape background({static_cast<float>(width_), 39.f});
    background.setPosition({static_cast<float>(x_), static_cast<float>(y_)});
    background.setFillColor(selected ? sf::Color(41, 110, 153) : sf::Color(42, 53, 71));
    background.setOutlineThickness(1.f);
    background.setOutlineColor(selected ? sf::Color(120, 223, 237) : sf::Color(89, 104, 124));
    target.draw(background);

    const bool hasPicture = symbol_ == '/' || symbol_ == '!' || symbol_ == 'D' ||
                            symbol_ == '#' || symbol_ == '@' || symbol_ == '+';
    if (hasPicture)
        GameObject(symbol_).draw(target, sprites,
                                 static_cast<float>(x_ + 5),
                                 static_cast<float>(y_ + 3), 33.f); // תמונת הכלי

    sf::Text text(font, title_, 13);
    text.setFillColor(sf::Color::White);
    text.setPosition({static_cast<float>(x_ + (hasPicture ? 40 : 12)),
                      static_cast<float>(y_ + 9)});
    target.draw(text);
}
