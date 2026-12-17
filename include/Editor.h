#pragma once

#include "Board.h"
#include "Button.h"
#include "digger/Controller.h"
#include <SFML/Graphics.hpp>
#include <optional>
#include <string>
#include <vector>

class Editor {
public:
    Editor(Board board, const std::filesystem::path& directory);
    void run();

private:
    Board board_;
    std::filesystem::path boardFile_;
    sf::Font font_;
    sf::Texture sprites_; // כל התמונות נטענות פעם אחת
    char selected_ = '#';
    std::string status_ = "בחרו כלי ולחצו על הלוח";
    std::string missingPlayerMessage_;
    std::optional<digger::Controller> game_;
    digger::Gift shownGift_ = digger::Gift::None;
    sf::Clock giftClock_;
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
