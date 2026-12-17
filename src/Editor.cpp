#include "Editor.h"
#include "BoardInput.h"
#include "GameObject.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <stdexcept>
#include <utility>

namespace {
constexpr int toolbarHeight = 132;
constexpr int footerHeight = 48;
constexpr std::array<char, 7> toolOrder = {'/', '!', 'D', '#', '@', '+', 'E'};

void drawBox(sf::RenderTarget& target, float x, float y, float width, float height,
             sf::Color color, sf::Color border = sf::Color::Transparent,
             float borderWidth = 0.f)
{
    sf::RectangleShape shape({width, height});
    shape.setPosition({x, y});
    shape.setFillColor(color);
    shape.setOutlineColor(border);
    shape.setOutlineThickness(borderWidth);
    target.draw(shape);
}

void drawText(sf::RenderTarget& target, const sf::Font& font,
              const std::string& value, float x, float y,
              unsigned size, sf::Color color)
{
    sf::Text text(font, value, size);
    text.setFillColor(color);
    text.setPosition({x, y});
    target.draw(text);
}

sf::String hebrew(const std::string& utf8)
{
    return sf::String::fromUtf8(utf8.begin(), utf8.end());
}
} // namespace

Editor::Editor(Board board) : board_(std::move(board))
{
    if (!font_.openFromFile("resources/DejaVuSans.ttf"))
        throw std::runtime_error("Missing resources/DejaVuSans.ttf");
    if (!sprites_.loadFromFile("resources/digger_sprites.png"))
        throw std::runtime_error("Missing resources/digger_sprites.png");
    sprites_.setSmooth(true); // ציור חד גם כשהתמונה מוקטנת
}

void Editor::calculateLayout()
{
    const sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;
    const int maxWidth = std::max(750, static_cast<int>(desktop.x) - 90);
    const int maxHeight = std::max(370, static_cast<int>(desktop.y) - 100);
    tile_ = std::min({46, (maxWidth - 44) / board_.columns(),
                       (maxHeight - toolbarHeight - footerHeight - 22) / board_.rows()});
    tile_ = std::max(1, tile_); // מונע חלוקה באפס בלוח גדול
    width_ = static_cast<unsigned>(std::max(750, board_.columns() * tile_ + 44));
    height_ = static_cast<unsigned>(std::max(315, board_.rows() * tile_ +
                                          toolbarHeight + footerHeight + 22));
    left_ = (static_cast<int>(width_) - board_.columns() * tile_) / 2;
    top_ = toolbarHeight + 10;
}

bool Editor::editAt(sf::Vector2i point, char symbol)
{
    const int x = point.x - left_, y = point.y - top_;
    if (x < 0 || y < 0 || x >= board_.columns() * tile_ ||
        y >= board_.rows() * tile_) return false;
    if (!board_.edit(y / tile_, x / tile_, symbol)) return false;
    status_ = "Unsaved changes - press SAVE";
    return true;
}

void Editor::paint(sf::RenderWindow& window, sf::Vector2i mouse,
                   const std::vector<Button>& buttons) const
{
    drawBox(window, 0, 0, static_cast<float>(width_),
            static_cast<float>(toolbarHeight), sf::Color(26, 36, 51));
    drawText(window, font_, "DIGGER  /  LEVEL EDITOR", 19, 7, 22,
             sf::Color(222, 240, 249));

    for (const Button& button : buttons)
        button.draw(window, font_, sprites_, selected_); // ציור כל כפתור

    drawText(window, font_, std::to_string(board_.rows()) + " rows x " +
             std::to_string(board_.columns()) + " cols", 440, 103, 15,
             sf::Color(183, 205, 214));

    for (int row = 0; row < board_.rows(); ++row) {
        for (int column = 0; column < board_.columns(); ++column) {
            const float x = static_cast<float>(left_ + column * tile_);
            const float y = static_cast<float>(top_ + row * tile_);
            drawBox(window, x, y, static_cast<float>(tile_),
                    static_cast<float>(tile_), sf::Color(230, 235, 240),
                    sf::Color(198, 207, 216), -0.5f); // רקע המשבצת
            GameObject(board_.at(row, column)).draw(
                window, sprites_, x, y, static_cast<float>(tile_)); // תמונת האובייקט
        }
    }

    if (tile_ > 2 && mouse.x >= left_ && mouse.y >= top_) {
        const int col = (mouse.x - left_) / tile_;
        const int row = (mouse.y - top_) / tile_;
        if (col < board_.columns() && row < board_.rows()) {
            const char current = board_.at(row, col);
            const bool canEdit = selected_ == 'E' ? current != ' ' : current != selected_;
            drawBox(window, static_cast<float>(left_ + col * tile_ + 1),
                    static_cast<float>(top_ + row * tile_ + 1),
                    static_cast<float>(tile_ - 2), static_cast<float>(tile_ - 2),
                    sf::Color::Transparent,
                    canEdit ? sf::Color(40, 168, 190) : sf::Color(206, 96, 96), 2.f);
            // Show the selected object at the pointer before placing it.
            if (selected_ == 'E') {
                const float half = static_cast<float>(std::max(10, tile_ / 3));
                const sf::Color red(220, 45, 55);
                sf::VertexArray cross(sf::PrimitiveType::Lines, 4);
                cross[0].position = {mouse.x - half, mouse.y - half};
                cross[1].position = {mouse.x + half, mouse.y + half};
                cross[2].position = {mouse.x + half, mouse.y - half};
                cross[3].position = {mouse.x - half, mouse.y + half};
                for (std::size_t i = 0; i < 4; ++i) cross[i].color = red;
                window.draw(cross);
            } else {
                const float previewSize = static_cast<float>(std::max(24, tile_));
                GameObject(selected_).draw(window, sprites_,
                    mouse.x - previewSize / 2.f, mouse.y - previewSize / 2.f,
                    previewSize);
            }
        }
    }

    drawBox(window, 0, static_cast<float>(height_ - footerHeight),
            static_cast<float>(width_), static_cast<float>(footerHeight),
            sf::Color(26, 36, 51));
    drawText(window, font_, status_, 20, static_cast<float>(height_ - 35),
             15, sf::Color(207, 224, 226));

    if (missingPlayerMessage_) {
        drawBox(window, 0, 0, static_cast<float>(width_), static_cast<float>(height_),
                sf::Color(0, 0, 0, 165));
        const float center = width_ / 2.f;
        const float y = height_ / 2.f;
        drawBox(window, center - 235, y - 95, 470, 190,
                sf::Color(242, 246, 249), sf::Color(41, 110, 153), 2.f);
        sf::Text message(font_, hebrew("כדי לשמור, יש להוסיף שחקן ללוח"), 22);
        message.setFillColor(sf::Color(26, 36, 51));
        message.setPosition({center - message.getLocalBounds().size.x / 2.f, y - 56});
        window.draw(message);
        drawBox(window, center - 70, y + 12, 140, 48, sf::Color(41, 110, 153));
        sf::Text back(font_, hebrew("חזור"), 22);
        back.setFillColor(sf::Color::White);
        back.setPosition({center - back.getLocalBounds().size.x / 2.f, y + 20});
        window.draw(back);
    }
}

void Editor::run()
{
    for (;;) {
        calculateLayout(); // התאמת גודל החלון ללוח
        sf::RenderWindow window(sf::VideoMode({width_, height_}),
                                "Digger Level Editor",
                                sf::Style::Titlebar | sf::Style::Close);
        window.setFramerateLimit(60);
        bool requestNew = false;
        bool dragging = false;
        char dragSymbol = ' ';
        sf::Vector2i lastDragPosition;
        const auto onBoard = [this](sf::Vector2i point) {
            return point.x >= left_ && point.y >= top_ &&
                   point.x < left_ + board_.columns() * tile_ &&
                   point.y < top_ + board_.rows() * tile_;
        };
        std::vector<Button> buttons;
        const std::array<std::pair<char, const char*>, 6> tools = {{{'/', "PLAYER"},
            {'!', "MONSTER"}, {'D', "DIAMOND"}, {'#', "WALL"},
            {'@', "STONE"}, {'+', "GIFT"}}};

        for (std::size_t i = 0; i < tools.size(); ++i) {
            const char symbol = tools[i].first;
            buttons.emplace_back(tools[i].second, 19 + static_cast<int>(i) * 120,
                                 52, 112, symbol, [this, symbol] {
                selected_ = symbol; // הכלי נשאר נבחר עד החלפתו
                status_ = "Click a tile to place an object";
            });
        }
        buttons.emplace_back("ERASE", 19, 94, 112, 'E', [this] {
            selected_ = 'E'; // מצב מחיקה מתמשך
            status_ = "Click tiles to erase";
        });
        buttons.emplace_back("NEW BOARD", 139, 94, 153, '\0', [&] {
            requestNew = true;
            window.close(); // סוגרים לפני בקשת הממדים במסוף
        });
        buttons.emplace_back("SAVE", 300, 94, 112, '\0', [this] {
            if (!board_.hasPlayer()) {
                missingPlayerMessage_ = true;
                return; // משאיר את הקובץ הקודם ללא שינוי
            }
            status_ = board_.save("Board.txt") ? "Saved Board.txt" :
                                                "Could not save Board.txt";
        });

        while (window.isOpen()) {
            while (const auto event = window.pollEvent()) {
                if (event->is<sf::Event::Closed>()) window.close();
                if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                    if (key->code == sf::Keyboard::Key::Escape) {
                        if (missingPlayerMessage_) missingPlayerMessage_ = false;
                        else window.close();
                    }
                }
                if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
                    if (!missingPlayerMessage_ && wheel->wheel == sf::Mouse::Wheel::Vertical &&
                        wheel->delta != 0.f) {
                        auto it = std::find(toolOrder.begin(), toolOrder.end(), selected_);
                        int index = static_cast<int>(it - toolOrder.begin());
                        if (index == static_cast<int>(toolOrder.size())) index = 0;
                        const int direction = wheel->delta > 0.f ? -1 : 1;
                        index = (index + direction + static_cast<int>(toolOrder.size())) %
                                static_cast<int>(toolOrder.size());
                        selected_ = toolOrder[static_cast<std::size_t>(index)];
                        status_ = selected_ == 'E' ? "ERASE selected" :
                                                        "Tool selected - click a tile";
                    }
                }
                if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (missingPlayerMessage_) {
                        const float center = width_ / 2.f;
                        const float y = height_ / 2.f;
                        if (mouse->button == sf::Mouse::Button::Left &&
                            mouse->position.x >= center - 70 && mouse->position.x < center + 70 &&
                            mouse->position.y >= y + 12 && mouse->position.y < y + 60)
                            missingPlayerMessage_ = false;
                        continue;
                    }
                    if (mouse->button == sf::Mouse::Button::Left &&
                        mouse->position.y < toolbarHeight) {
                        for (const Button& button : buttons)
                            if (button.handleClick(mouse->position)) break;
                    } else if (mouse->button == sf::Mouse::Button::Left ||
                               mouse->button == sf::Mouse::Button::Right) {
                        const char symbol = mouse->button == sf::Mouse::Button::Right ||
                                            selected_ == 'E' ? ' ' : selected_;
                        if (onBoard(mouse->position)) {
                            dragging = true;
                            dragSymbol = symbol;
                            lastDragPosition = mouse->position;
                            editAt(mouse->position, dragSymbol);
                        }
                    }
                }
                if (const auto* mouse = event->getIf<sf::Event::MouseMoved>()) {
                    if (dragging && !missingPlayerMessage_) {
                        const sf::Vector2i end = mouse->position;
                        const int dx = end.x - lastDragPosition.x;
                        const int dy = end.y - lastDragPosition.y;
                        const int steps = std::max(1, std::max(std::abs(dx), std::abs(dy)) /
                                                        std::max(1, tile_ / 3));
                        for (int i = 1; i <= steps; ++i) {
                            const sf::Vector2i point(lastDragPosition.x + dx * i / steps,
                                                     lastDragPosition.y + dy * i / steps);
                            if (onBoard(point)) editAt(point, dragSymbol);
                        }
                        lastDragPosition = end;
                    }
                }
                if (const auto* mouse = event->getIf<sf::Event::MouseButtonReleased>()) {
                    if (mouse->button == sf::Mouse::Button::Left ||
                        mouse->button == sf::Mouse::Button::Right) dragging = false;
                }
            }
            if (!window.isOpen()) break;
            const sf::Vector2i mouse = sf::Mouse::getPosition(window);
            const bool overBoard = !missingPlayerMessage_ &&
                mouse.x >= left_ && mouse.y >= top_ &&
                mouse.x < left_ + board_.columns() * tile_ &&
                mouse.y < top_ + board_.rows() * tile_;
            window.setMouseCursorVisible(!overBoard);
            window.clear(sf::Color(217, 224, 226));
            paint(window, mouse, buttons);
            window.display();
        }
        if (!requestNew) return;
        const auto [rows, columns] = readBoardSize();
        board_ = Board(rows, columns); // לוח חדש בלי אובייקטים
        selected_ = '#';
        status_ = "New board - press SAVE when ready";
    }
}
