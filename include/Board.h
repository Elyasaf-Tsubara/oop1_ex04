#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class Board {
public:
    Board(int rows, int columns);

    static std::optional<Board> load(const std::filesystem::path& filename);
    bool save(const std::filesystem::path& filename) const;

    int rows() const { return static_cast<int>(cells_.size()); }
    int columns() const { return static_cast<int>(cells_.front().size()); }
    char at(int row, int column) const { return cells_[row][column]; }
    bool hasPlayer() const { return player_.has_value(); } // האם יש שחקן בלוח
    bool edit(int row, int column, char symbol);

private:
    std::vector<std::string> cells_; // התווים של כל שורות הלוח
    std::optional<std::pair<int, int>> player_; // מקום השחקן אם קיים
};
