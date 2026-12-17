#include "Board.h"
#include "BoardInput.h"
#include "Editor.h"

#include <exception>
#include <iostream>
#include <utility>

int main()
{
    try {
        auto saved = Board::load("Board.txt"); // טעינת שלב שמור אם קיים
        if (saved) {
            Editor(std::move(*saved)).run();
        } else {
            const auto [rows, columns] = readBoardSize(); // לוח חדש במסוף
            Editor(Board(rows, columns)).run();
        }
    } catch (const std::exception& error) {
        std::cerr << "שגיאה: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
