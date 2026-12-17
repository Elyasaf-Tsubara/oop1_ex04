#include "BoardInput.h"

#include <iostream>
#include <limits>
#include <stdexcept>

std::pair<int, int> readBoardSize()
{
    for (;;) {
        std::cout << "הכניסו מספר שורות ומספר עמודות (1 עד 100): " << std::flush;
        int rows = 0, columns = 0;
        if (std::cin >> rows >> columns && rows >= 1 && rows <= 100 &&
            columns >= 1 && columns <= 100) return {rows, columns};

        if (std::cin.eof()) throw std::runtime_error("לא הוזנו מידות ללוח");
        std::cout << "יש להזין שני מספרים בין 1 ל־100.\n";
        std::cin.clear(); // מאפשר ניסיון נוסף אחרי קלט שגוי
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}
