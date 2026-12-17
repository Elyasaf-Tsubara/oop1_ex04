#include "Button.h"
#include "EditorUi.h"
#include "GameObject.h"

#include <utility>

Button::Button(std::string title, int x, int y, int width, char symbol,
               std::function<void()> action)
    : title_(std::move(title)), x_(x), y_(y), width_(width),
      symbol_(symbol), action_(std::move(action)) {}

bool Button::handleClick(sf::Vector2i point) const
{
    const int height = symbol_ == '\0' ? 52 : 83;
    if (point.x < x_ || point.x >= x_ + width_ ||
        point.y < y_ || point.y >= y_ + height) return false;
    action_(); // כל כפתור מבצע את הפעולה שלו
    return true;
}

void Button::draw(sf::RenderTarget& target, const sf::Font& font,
                  const sf::Texture& sprites, char selectedTool) const
{
    const bool tool = symbol_ != '\0';
    const bool selected = tool && symbol_ == selectedTool;
    const bool primary = !tool && (title_ == "שמירת שלב" || title_ == "שחק");
    if (tool) {
        const float center = x_ + width_ / 2.f;
        sf::CircleShape background(31.f);
        background.setPosition({center - 31.f, static_cast<float>(y_)});
        background.setFillColor(selected ? sf::Color(157, 107, 73) : sf::Color(250, 241, 228, 230));
        background.setOutlineThickness(2.f);
        background.setOutlineColor(selected ? sf::Color(112, 70, 44) : sf::Color::White);
        target.draw(background);
    } else {
        const auto x = static_cast<float>(x_), y = static_cast<float>(y_);
        const auto width = static_cast<float>(width_);
        editorUi::roundedBox(target, x, y, width, 52.f, 24.f,
                             primary ? sf::Color(99, 59, 40) : sf::Color(239, 222, 200, 225),
                             primary ? sf::Color(136, 89, 62) : sf::Color(255, 249, 239));
        editorUi::roundedBox(target, x + 5.f, y + 3.f, width - 10.f, 23.f, 11.f,
                             sf::Color(255, 246, 230, primary ? 28 : 78));
    }

    const bool hasPicture = symbol_ == '/' || symbol_ == '!' || symbol_ == 'D' ||
                            symbol_ == '#' || symbol_ == '@' || symbol_ == '+';
    if (hasPicture)
        GameObject(symbol_).draw(target, sprites,
                                 x_ + width_ / 2.f - 25.f,
                                 static_cast<float>(y_ + 6), 50.f);
    if (symbol_ == 'E') {
        sf::VertexArray cross(sf::PrimitiveType::Lines, 4);
        const float x = x_ + width_ / 2.f, y = y_ + 31.f;
        cross[0].position = {x - 13, y - 13}; cross[1].position = {x + 13, y + 13};
        cross[2].position = {x + 13, y - 13}; cross[3].position = {x - 13, y + 13};
        for (std::size_t i = 0; i < 4; ++i) cross[i].color = sf::Color(211, 62, 61);
        target.draw(cross);
    }

    sf::Text text(font, editorUi::utf8(title_), tool ? 15 : 18);
    text.setFillColor(primary ? sf::Color::White :
                                                   sf::Color(65, 42, 31));
    editorUi::placeText(text, x_ + width_ / 2.f, static_cast<float>(y_ + (tool ? 64 : 14)), 0.5f);
    target.draw(text);
}
