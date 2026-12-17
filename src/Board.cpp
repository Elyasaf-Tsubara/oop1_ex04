#include "Board.h"

#include <fstream>
#include <stdexcept>
#include <utility>

Board::Board(int rows, int columns)
{
    if (rows < 1 || columns < 1 || rows > 100 || columns > 100)
        throw std::invalid_argument("Board dimensions must be between 1 and 100");
    cells_.assign(rows, std::string(columns, ' ')); // לוח ריק בגודל המבוקש
}

std::optional<Board> Board::load(const std::filesystem::path& filename)
{
    std::ifstream input(filename);
    if (!input) return std::nullopt;

    int rows = 0, columns = 0;
    if (!(input >> rows >> columns) || rows < 1 || columns < 1 || rows > 100 || columns > 100)
        throw std::runtime_error("Invalid board dimensions in Board.txt");
    std::string line;
    std::getline(input, line); // דילוג על סוף שורת הממדים
    Board board(rows, columns);
    for (int row = 0; row < rows; ++row) {
        if (!std::getline(input, line)) throw std::runtime_error("Missing board row");
        if (!line.empty() && line.back() == '\r') line.pop_back(); // סיום שורה בחלונות
        if (static_cast<int>(line.size()) != columns) throw std::runtime_error("Wrong board row width");
        for (int column = 0; column < columns; ++column) {
            const char symbol = line[column];
            if (symbol != ' ' && symbol != '/' && symbol != '!' && symbol != 'D' &&
                symbol != '#' && symbol != '@' && symbol != '+')
                throw std::runtime_error("Unknown character in Board.txt");
            if (symbol == '/' && board.player_) throw std::runtime_error("More than one player");
            board.edit(row, column, symbol);
        }
    }
    return board;
}

bool Board::save(const std::filesystem::path& filename) const
{
    if (!hasPlayer()) return false; // אין שמירה ללא שחקן
    std::ofstream output(filename, std::ios::trunc);
    if (!output) return false;
    output << rows() << ' ' << columns() << '\n';
    for (const std::string& row : cells_) output << row << '\n'; // שומר גם רווחים בסוף שורה
    output.flush();
    return output.good();
}

bool Board::edit(int row, int column, char symbol)
{
    if (row < 0 || row >= rows() || column < 0 || column >= columns()) return false;
    if (symbol != ' ' && symbol != '/' && symbol != '!' && symbol != 'D' &&
        symbol != '#' && symbol != '@' && symbol != '+') return false;

    if (cells_[row][column] == symbol) return false;
    if (cells_[row][column] == '/') player_.reset();
    if (symbol == '/') {
        if (player_) cells_[player_->first][player_->second] = ' '; // מחיקת השחקן הקודם
        player_ = std::make_pair(row, column);
    }
    cells_[row][column] = symbol;
    return true;
}
