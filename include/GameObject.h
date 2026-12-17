#pragma once

#include <SFML/Graphics.hpp>
#include <cstdint>

class GameObject {
public:
    explicit GameObject(char symbol) : symbol_(symbol) {}
    void draw(sf::RenderTarget& target, const sf::Texture& sprites,
              float x, float y, float size, std::uint8_t opacity = 255) const;

private:
    char symbol_; // התו שנשמר בלוח
};
