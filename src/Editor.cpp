#include "Editor.h"
#include "EditorUi.h"
#include "BoardInput.h"
#include "GameObject.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <stdexcept>
#include <utility>

namespace {
constexpr int toolbarHeight = 205;
constexpr int footerHeight = 48;
constexpr std::array<char, 7> toolOrder = {'/', '!', 'D', '#', '@', '+', 'E'};

std::optional<digger::Move> gameMove(sf::Keyboard::Key key)
{
    using Key = sf::Keyboard::Key;
    using Move = digger::Move;
    switch (key)
    {
    case Key::Up:    return Move::Up;
    case Key::Down:  return Move::Down;
    case Key::Left:  return Move::Left;
    case Key::Right: return Move::Right;
    case Key::Space: return Move::Wait;
    default: return std::nullopt;
    }
}

std::string_view giftText(digger::Gift gift)
{
    using Gift = digger::Gift;
    switch (gift)
    {
    case Gift::Points20: return "קיבלתם 20 נקודות!";
    case Gift::Points50: return "קיבלתם 50 נקודות!";
    case Gift::Life1:    return "קיבלתם עוד חיים!";
    case Gift::Life2:    return "קיבלתם עוד שני חיים!";
    case Gift::Empty:    return "איזה באסה, המתנה ריקה. לפחות הקופסה יפה!";
    default:             return {};
    }
}

std::string gameStatus(const digger::Controller& game)
{
    using Outcome = digger::Outcome;
    switch (game.outcome())
    {
    case Outcome::Caught: return "מפלצת תפסה אותך. ירד לך חיים אחד.";
    case Outcome::Won:
        return "השלב הושלם. יהלומים שנאספו: " +
               std::to_string(game.diamondsCollected());
    case Outcome::Lost:   return "נגמרו החיים. אפשר להתחיל מחדש או לחזור לעורך.";
    default: return "זזים עם החצים. רווח מעביר תור בלי לזוז.";
    }
}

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

} // namespace

Editor::Editor(Board board, const std::filesystem::path& directory)
    : board_(std::move(board)), boardFile_(directory / "Board.txt")
{
    if (!font_.openFromFile(directory / "resources" / "DejaVuSans.ttf"))
        throw std::runtime_error("Missing resources/DejaVuSans.ttf");
    if (!sprites_.loadFromFile(directory / "resources" / "digger_sprites.png"))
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
    status_ = "יש שינויים שלא נשמרו";
    return true;
}

void Editor::paint(sf::RenderWindow& window, sf::Vector2i mouse,
                   const std::vector<Button>& buttons) const
{
    editorUi::roundedBox(window, 12, 10, static_cast<float>(width_ - 24), 86, 24,
                   sf::Color(250, 244, 233, 230), sf::Color(255, 249, 239));
    editorUi::roundedBox(window, 12, 105, static_cast<float>(width_ - 24), 92, 26,
                   sf::Color(250, 244, 233, 210), sf::Color(255, 249, 239));
    sf::Text heading(font_, editorUi::utf8(editorUi::title), 23);
    heading.setFillColor(sf::Color(65, 42, 31));
    editorUi::placeText(heading, width_ - 28.f, 22.f, 1.f);
    window.draw(heading);
    const std::string metrics = game_
        ? "ניקוד: " + std::to_string(game_->score()) +
          "   חיים: " + std::to_string(game_->lives()) +
          "   יהלומים שנותרו: " +
          std::to_string(game_->stage().getRemainingDiamonds()) +
          "   אבנים שנותרו: " +
          std::to_string(game_->stage().getRemainingStoneAllowance())
        : "שורות: " + std::to_string(board_.rows()) +
          "   עמודות: " + std::to_string(board_.columns());
    sf::Text dimensions(font_, editorUi::utf8(metrics), 15);
    dimensions.setFillColor(sf::Color(117, 86, 64));
    editorUi::placeText(dimensions, width_ - 28.f, 58.f, 1.f);
    window.draw(dimensions);

    for (const Button& button : buttons)
        button.draw(window, font_, sprites_, selected_); // ציור כל כפתור

    for (int row = 0; row < board_.rows(); ++row) {
        for (int column = 0; column < board_.columns(); ++column) {
            const float x = static_cast<float>(left_ + column * tile_);
            const float y = static_cast<float>(top_ + row * tile_);
            const float cellSize = static_cast<float>(tile_ - (tile_ >= 4 ? 1 : 0));
            drawBox(window, x, y, cellSize, cellSize, sf::Color(247, 239, 226));
            const char tile = game_ ? game_->stage().at(row, column) :
                                      board_.at(row, column);
            GameObject(tile).draw(
                window, sprites_, x, y, static_cast<float>(tile_)); // תמונת האובייקט
        }
    }

    if (game_) {
        const auto drawActor = [&](digger::Location point, char symbol) {
            GameObject(symbol).draw(window, sprites_,
                static_cast<float>(left_ + point.col * tile_),
                static_cast<float>(top_ + point.row * tile_),
                static_cast<float>(tile_));
        };
        drawActor(game_->player(), '/');
        game_->forEachMonster([&](digger::Location p) { drawActor(p, '!'); });
        sf::Text mode(font_, editorUi::utf8("מצב משחק"), 24);
        mode.setFillColor(sf::Color(65, 42, 31));
        editorUi::placeText(mode, width_ / 2.f, 129.f, 0.5f);
        window.draw(mode);
        if (shownGift_ != digger::Gift::None &&
            giftClock_.getElapsedTime() < sf::milliseconds(2800)) {
            sf::Text gift(font_, editorUi::utf8(giftText(shownGift_)), 19);
            gift.setFillColor(sf::Color(70, 40, 22));
            const float center = width_ / 2.f;
            const float wide = gift.getLocalBounds().size.x + 44.f;
            editorUi::roundedBox(window, center - wide / 2.f, 162.f, wide,
                                  35.f, 15.f, sf::Color(255, 224, 160));
            editorUi::placeText(gift, center, 166.f, 0.5f);
            window.draw(gift);
        }
    }

    if (!game_ && tile_ > 2 && mouse.x >= left_ && mouse.y >= top_) {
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
                    previewSize, 165);
            }
        }
    }

    drawBox(window, 0, static_cast<float>(height_ - footerHeight),
            static_cast<float>(width_), static_cast<float>(footerHeight),
            sf::Color(96, 65, 47));
    sf::Text status(font_, editorUi::utf8(game_ ? gameStatus(*game_) : status_), 15);
    status.setFillColor(sf::Color(255, 246, 232));
    editorUi::placeText(status, width_ - 25.f, height_ - 35.f, 1.f);
    window.draw(status);

    if (!missingPlayerMessage_.empty()) {
        drawBox(window, 0, 0, static_cast<float>(width_), static_cast<float>(height_),
                sf::Color(0, 0, 0, 165));
        const float center = width_ / 2.f;
        const float y = height_ / 2.f;
        editorUi::roundedBox(window, center - 235, y - 95, 470, 190, 23,
                       sf::Color(250, 241, 227));
        sf::Text message(font_, editorUi::utf8(missingPlayerMessage_), 22);
        message.setFillColor(sf::Color(65, 42, 31));
        editorUi::placeText(message, center, y - 56.f, 0.5f);
        window.draw(message);
        editorUi::roundedBox(window, center - 70, y + 12, 140, 48, 21,
                       sf::Color(92, 55, 38));
        sf::Text back(font_, editorUi::utf8("חזור"), 22);
        back.setFillColor(sf::Color::White);
        editorUi::placeText(back, center, y + 20.f, 0.5f);
        window.draw(back);
    }
}

void Editor::run()
{
    for (;;) {
        calculateLayout(); // התאמת גודל החלון ללוח
        sf::RenderWindow window(sf::VideoMode({width_, height_}),
                                editorUi::utf8(editorUi::title),
                                sf::Style::Titlebar | sf::Style::Close);
        window.setFramerateLimit(60);
        window.setKeyRepeatEnabled(false); // לחיצה אחת שווה תור אחד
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
        const std::array<std::pair<char, const char*>, 6> tools = {{{'/', "שחקן"},
            {'!', "מפלצת"}, {'D', "יהלום"}, {'#', "קיר"},
            {'@', "אבן"}, {'+', "מתנה"}}};

        for (std::size_t i = 0; i < tools.size(); ++i) {
            const char symbol = tools[i].first;
            const int toolWidth = (static_cast<int>(width_) - 32) / 7;
            buttons.emplace_back(tools[i].second, 16 + static_cast<int>(i) * toolWidth,
                                 110, toolWidth, symbol, [this, symbol] {
                selected_ = symbol; // הכלי נשאר נבחר עד החלפתו
                status_ = "לחצו על הלוח כדי להניח פריט";
            });
        }
        const int toolWidth = (static_cast<int>(width_) - 32) / 7;
        buttons.emplace_back("מחק", 16 + 6 * toolWidth, 110, toolWidth, 'E', [this] {
            selected_ = 'E'; // מצב מחיקה מתמשך
            status_ = "לחצו או גררו כדי למחוק";
        });
        buttons.emplace_back("דף חלק", 156, 27, 118, '\0', [&] {
            requestNew = true;
            window.close(); // סוגרים לפני בקשת הממדים במסוף
        });
        buttons.emplace_back("שמירת שלב", 24, 27, 122, '\0', [this] {
            if (!board_.hasPlayer()) {
                missingPlayerMessage_ = "כדי לשמור, יש להוסיף שחקן ללוח";
                return; // משאיר את הקובץ הקודם ללא שינוי
            }
            status_ = board_.save(boardFile_) ? "השלב נשמר בהצלחה" :
                                                "לא ניתן לשמור את השלב";
        });

        buttons.emplace_back("שחק", 284, 27, 99, '\0', [&] {
            if (!board_.hasPlayer()) {
                missingPlayerMessage_ = "כדי לשחק, יש להוסיף שחקן ללוח";
                return;
            }
            dragging = false;
            shownGift_ = digger::Gift::None;
            game_.emplace(board_); // משחקים על עותק, בלי לשנות את העורך.
        });
        std::vector<Button> playButtons;
        playButtons.emplace_back("חזרה לעורך", 24, 27, 131, '\0',
                                 [this] { game_.reset(); });
        playButtons.emplace_back("התחלה מחדש", 165, 27, 133, '\0',
                                 [this] {
                                     shownGift_ = digger::Gift::None;
                                     game_.emplace(board_);
                                 });

        while (window.isOpen()) {
            while (const auto event = window.pollEvent()) {
                if (event->is<sf::Event::Closed>()) {
                    window.close();
                    break;
                }
                if (event->is<sf::Event::FocusLost>()) dragging = false;
                if (game_) {
                    if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                        if (key->code == sf::Keyboard::Key::Escape) game_.reset();
                        else if (const auto move = gameMove(key->code)) {
                            game_->takeTurn(*move);
                            const auto reward = game_->lastGift();
                            if (reward != digger::Gift::None) {
                                shownGift_ = reward;
                                giftClock_.restart();
                            }
                        }
                    }
                    if (const auto* click =
                            event->getIf<sf::Event::MouseButtonPressed>())
                        if (click->button == sf::Mouse::Button::Left)
                            for (const Button& button : playButtons)
                                if (button.handleClick(click->position)) break;
                    continue;
                }
                if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                    if (key->code == sf::Keyboard::Key::Escape) {
                        if (!missingPlayerMessage_.empty()) missingPlayerMessage_.clear();
                        else window.close();
                    }
                }
                if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
                    if (missingPlayerMessage_.empty() && wheel->wheel == sf::Mouse::Wheel::Vertical &&
                        wheel->delta != 0.f) {
                        auto it = std::find(toolOrder.begin(), toolOrder.end(), selected_);
                        int index = static_cast<int>(it - toolOrder.begin());
                        if (index == static_cast<int>(toolOrder.size())) index = 0;
                        const int direction = wheel->delta > 0.f ? -1 : 1;
                        index = (index + direction + static_cast<int>(toolOrder.size())) %
                                static_cast<int>(toolOrder.size());
                        selected_ = toolOrder[static_cast<std::size_t>(index)];
                        status_ = selected_ == 'E' ? "המחק נבחר" :
                                                        "הכלי נבחר; לחצו על הלוח";
                    }
                }
                if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (!missingPlayerMessage_.empty()) {
                        const float center = width_ / 2.f;
                        const float y = height_ / 2.f;
                        if (mouse->button == sf::Mouse::Button::Left &&
                            mouse->position.x >= center - 70 && mouse->position.x < center + 70 &&
                            mouse->position.y >= y + 12 && mouse->position.y < y + 60)
                            missingPlayerMessage_.clear();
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
                    if (dragging && missingPlayerMessage_.empty()) {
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
            const bool overBoard = !game_ && tile_ > 2 && missingPlayerMessage_.empty() &&
                mouse.x >= left_ && mouse.y >= top_ &&
                mouse.x < left_ + board_.columns() * tile_ &&
                mouse.y < top_ + board_.rows() * tile_;
            window.setMouseCursorVisible(!overBoard);
            window.clear(sf::Color(228, 211, 188));
            paint(window, mouse, game_ ? playButtons : buttons);
            window.display();
        }
        if (!requestNew) return;
        const auto [rows, columns] = readBoardSize();
        board_ = Board(rows, columns); // לוח חדש בלי אובייקטים
        selected_ = '#';
        status_ = "לוח חדש; שמרו את השלב כשתסיימו";
    }
}
