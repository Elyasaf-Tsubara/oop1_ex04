#pragma once

#include "digger/Location.h"
#include <string>
#include <vector>

class Board;

namespace digger {
// Mutable play copy; the editor's Board and file format stay unchanged.
class Stage
{
public:
    explicit Stage(const ::Board& board);
    int rows() const;
    int columns() const;
    char at(int row, int column) const;
    Location getPlayerStart() const;
    const std::vector<Location>& getMonsterStarts() const;
    bool canMoveTo(const Location& location) const;
    bool tryEnterForPlayer(const Location& location);
    bool collectDiamond(const Location& location);
    bool collectGift(const Location& location);
    int getRemainingDiamonds() const;
    std::vector<Location> getDiamondLocations() const;
    bool hasDiamondAt(const Location& location) const;
    int getRemainingStoneAllowance() const;

private:
    bool isInside(const Location& location) const;
    std::vector<std::string> m_board;
    int m_remainingStones = 0;
    Location m_playerStart{};
    std::vector<Location> m_monsterStarts;
    int m_remainingDiamonds = 0;
};
} // namespace digger
