#pragma once

#include <SFML/Graphics.hpp>
#include <functional>
#include <string>

class Button {
public:
    Button(std::string title, int x, int y, int width, char symbol,
           std::function<void()> action);
    bool handleClick(sf::Vector2i point) const;
    void draw(sf::RenderTarget& target, const sf::Font& font,
              const sf::Texture& sprites, char selectedTool) const;

private:
    std::string title_;
    int x_, y_, width_;
    char symbol_; // תו של כלי, או תו ריק לפעולה
    std::function<void()> action_; // מה קורה בלחיצה
};
