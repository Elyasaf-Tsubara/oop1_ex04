#pragma once

#include <SFML/Graphics.hpp>

class GameObject {
public:
    explicit GameObject(char symbol) : symbol_(symbol) {}
    void draw(sf::RenderTarget& target, const sf::Texture& sprites,
              float x, float y, float size) const;

private:
    char symbol_; // התו שנשמר בלוח
};
