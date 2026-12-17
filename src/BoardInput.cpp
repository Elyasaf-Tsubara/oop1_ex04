#include "BoardInput.h"

#include <iostream>
#include <limits>
#include <stdexcept>

std::pair<int, int> readBoardSize()
{
    for (;;) {
        std::cout << "Enter rows and columns (1-100): " << std::flush;
        int rows = 0, columns = 0;
        if (std::cin >> rows >> columns && rows >= 1 && rows <= 100 &&
            columns >= 1 && columns <= 100) return {rows, columns};

        if (std::cin.eof()) throw std::runtime_error("No board size entered");
        std::cout << "Please enter two numbers from 1 to 100.\n";
        std::cin.clear(); // מאפשר ניסיון נוסף אחרי קלט שגוי
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}
