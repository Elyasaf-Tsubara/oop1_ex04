// Board mechanics from exercise 2, with a rectangular editor snapshot.
#include "digger/Stage.h"
#include "Board.h"

#include <stdexcept>

namespace digger {
Stage::Stage(const ::Board& board)
{
    if (!board.hasPlayer())
        throw std::invalid_argument("Cannot play a stage without a Digger");

    m_board.assign(board.rows(), std::string(board.columns(), ' '));
    for (int row = 0; row < board.rows(); ++row)
        for (int col = 0; col < board.columns(); ++col)
        {
            const char cell = board.at(row, col);
            if (cell == '/')
                m_playerStart = {row, col};
            else if (cell == '!')
                m_monsterStarts.push_back({row, col});
            else
                m_board[row][col] = cell;

            if (cell == 'D') ++m_remainingDiamonds;
            // Exercise 4 has no separate stone allowance; count placed stones.
            if (cell == '@') ++m_remainingStones;
        }
}

int Stage::rows() const { return static_cast<int>(m_board.size()); }
int Stage::columns() const { return static_cast<int>(m_board.front().size()); }
char Stage::at(int row, int col) const { return m_board[row][col]; }

Location Stage::getPlayerStart() const
{
    return m_playerStart;
}

const std::vector<Location>& Stage::getMonsterStarts() const
{
    return m_monsterStarts;
}

// ------------------------------------------------------------
// בודק אם השורה והעמודה נמצאות בגבולות הלוח.
bool Stage::isInside(const Location& location) const
{
    return location.row >= 0 && location.row < rows()
        && location.col >= 0 && location.col < columns();
}

// ------------------------------------------------------------
// בודק מעבר בגבולות הלוח תוך חסימת קירות ואבנים.
bool Stage::canMoveTo(const Location& location) const
{
    if (!isInside(location))
    {
        return false;
    }

    const auto row = static_cast<std::size_t>(location.row);
    const auto col = static_cast<std::size_t>(location.col);
    const char cell = m_board[row][col];
    return cell != '#' && cell != '@';
}

// ------------------------------------------------------------
// בודק כניסה לדיגר ומסיר אבן אם המכסה מאפשרת.
bool Stage::tryEnterForPlayer(const Location& location)
{
    if (!isInside(location))
    {
        return false;
    }

    const auto row = static_cast<std::size_t>(location.row);
    const auto col = static_cast<std::size_t>(location.col);
    char& cell = m_board[row][col];
    if (cell == '@')
    {
        if (m_remainingStones == 0)
        {
            return false;
        }
        cell = ' ';
        --m_remainingStones;
    }
    return cell != '#';
}

bool Stage::collectGift(const Location& location)
{
    if (!isInside(location)) return false;
    auto& cell = m_board[location.row][location.col];
    if (cell != '+') return false;
    cell = ' ';
    return true;
}

// ------------------------------------------------------------
// מסיר יהלום מהלוח ומעדכן את מספר היהלומים שנותרו.
bool Stage::collectDiamond(const Location& location)
{
    if (!canMoveTo(location)) // מיקום פסול
    {
        return false;
    }
    const auto row = static_cast<std::size_t>(location.row);
    const auto col = static_cast<std::size_t>(location.col);
    if (m_board[row][col] == 'D') // זיהוי יהלום
    {
        m_board[row][col] = ' ';
        --m_remainingDiamonds;
        return true;
    }
    return false;
}

// ------------------------------------------------------------
// מחזיר את מספר היהלומים שנותרו לאיסוף.
int Stage::getRemainingDiamonds() const
{
    return m_remainingDiamonds;
}

// ------------------------------------------------------------
// מחזיר את מיקומי היהלומים שעדיין נמצאים בלוח.
std::vector<Location> Stage::getDiamondLocations() const
{
    // רק יהלומים שעדיין בלוח יכולים לשמש יעד לשומרת.
    std::vector<Location> diamonds;
    for (int row = 0; row < rows(); ++row)
    {
        for (int col = 0; col < columns(); ++col)
        {
            if (m_board[static_cast<std::size_t>(row)]
                       [static_cast<std::size_t>(col)] == 'D')
            {
                diamonds.push_back({row, col});
            }
        }
    }
    return diamonds;
}

// ------------------------------------------------------------
// בודק אם במשבצת הנתונה נמצא יהלום.
bool Stage::hasDiamondAt(const Location& location) const
{
    return isInside(location)
        && m_board[static_cast<std::size_t>(location.row)]
                  [static_cast<std::size_t>(location.col)] == 'D';
}

// ------------------------------------------------------------
// מחזיר כמה אבנים עוד מותר לדיגר לאכול בשלב.
int Stage::getRemainingStoneAllowance() const
{
    return m_remainingStones;
}
} // namespace digger
