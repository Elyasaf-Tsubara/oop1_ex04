#pragma once

#include "Board.h"
#include "Button.h"
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

class Editor {
public:
    explicit Editor(Board board);
    void run();

private:
    Board board_;
    sf::Font font_;
    sf::Texture sprites_; // כל התמונות נטענות פעם אחת
    char selected_ = '#';
    std::string status_ = "Choose a tool, then click a tile";
    bool missingPlayerMessage_ = false;
    int tile_ = 36;
    int left_ = 20;
    int top_ = 148;
    unsigned int width_ = 840;
    unsigned int height_ = 650;

    void calculateLayout();
    void paint(sf::RenderWindow& window, sf::Vector2i mouse,
               const std::vector<Button>& buttons) const;
    bool editAt(sf::Vector2i point, char symbol);
};
