// תנועת המפלצות ומפות המרחקים המשמשות לבחירת הצעד הבא.
#include "digger/Controller.h"

#include <cstdlib>
#include <queue>

namespace digger {
namespace
{
constexpr int UNREACHABLE = -1;
constexpr Location DIRECTIONS[] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
constexpr int GUARD_RADIUS = 2;
constexpr int AMBUSH_DISTANCE = 2;

// ------------------------------------------------------------
// קורא את הערך שבמשבצת מתוך מפת המרחקים.
int distanceAt(const std::vector<std::vector<int>>& distances,
               const Location& location)
{
    return distances[static_cast<std::size_t>(location.row)]
                    [static_cast<std::size_t>(location.col)];
}
}

// ------------------------------------------------------------
// מציב מחדש את המפלצות במיקומי ההתחלה של השלב.
void Controller::resetMonsters()
{
    m_monsters.clear();
    for (const Location& start : m_board.getMonsterStarts())
    {
        m_monsters.push_back({start, DEFAULT_DIRECTION});
    }
}

// ------------------------------------------------------------
// מחשב ב-BFS את המרחק מכל משבצת ליעד הנגיש הקרוב.
std::vector<std::vector<int>> Controller::buildDistanceMap(
    const std::vector<Location>& targets, bool avoidDiamonds) const
{
    const auto rows = static_cast<std::size_t>(m_board.rows());
    const auto cols = static_cast<std::size_t>(m_board.columns());
    std::vector<std::vector<int>> distances(
        rows, std::vector<int>(cols, UNREACHABLE));
    std::queue<Location> pending;
    // מתחילים במרחק אפס מכל היעדים.
    for (const Location& target : targets)
    {
        distances[static_cast<std::size_t>(target.row)]
                 [static_cast<std::size_t>(target.col)] = 0;
        pending.push(target);
    }

    while (!pending.empty())
    {
        const Location current = pending.front();
        pending.pop();
        const int currentDistance = distances[static_cast<std::size_t>(current.row)]
                                             [static_cast<std::size_t>(current.col)];
        for (const Location& direction : DIRECTIONS)
        {
            const Location next{current.row + direction.row,
                                current.col + direction.col};
            if (!m_board.canMoveTo(next)
                || (avoidDiamonds && m_board.hasDiamondAt(next)))
            {
                continue;
            }
            int& distance = distances[static_cast<std::size_t>(next.row)]
                                     [static_cast<std::size_t>(next.col)];
            if (distance == UNREACHABLE)
            {
                // הביקור הראשון נותן את המרחק הקצר ביותר.
                distance = currentDistance + 1;
                pending.push(next);
            }
        }
    }
    return distances;
}

// ------------------------------------------------------------
// בוחר צעד אחד במסלול הקצר ביותר לפי מפת המרחקים.
Location Controller::chooseMonsterStep(
    const Location& monster,
    const std::vector<std::vector<int>>& distances) const
{
    const int currentDistance = distanceAt(distances, monster);
    if (currentDistance <= 0)
    {
        return monster;
    }
    for (const Location& direction : DIRECTIONS)
    {
        const Location next{monster.row + direction.row,
                            monster.col + direction.col};
        // צעד קצר ביותר מקטין את המרחק ליעד באחד.
        if (m_board.canMoveTo(next)
            && distanceAt(distances, next) == currentDistance - 1)
        {
            return next;
        }
    }
    return monster;
}

// ------------------------------------------------------------
// בודק אם אחת המפלצות נמצאת במיקום הנתון.
bool Controller::hasMonsterAt(const Location& location) const
{
    for (const Monster& monster : m_monsters)
    {
        if (monster.position == location)
        {
            return true;
        }
    }
    return false;
}

// ------------------------------------------------------------
// מאתר משבצות מותרות בטווח השמירה סביב היהלומים.
std::vector<Location> Controller::guardTargets() const
{
    std::vector<Location> targets;
    const auto rows = static_cast<std::size_t>(m_board.rows());
    const auto cols = static_cast<std::size_t>(m_board.columns());
    std::vector<std::vector<bool>> added(rows, std::vector<bool>(cols));
    for (const Location& diamond : m_board.getDiamondLocations())
    {
        for (int dr = -GUARD_RADIUS; dr <= GUARD_RADIUS; ++dr)
        {
            for (int dc = -GUARD_RADIUS; dc <= GUARD_RADIUS; ++dc)
            {
                const Location next{diamond.row + dr, diamond.col + dc};
                if (std::abs(dr) + std::abs(dc) > GUARD_RADIUS
                    || !m_board.canMoveTo(next) || m_board.hasDiamondAt(next))
                {
                    continue;
                }

                const auto row = static_cast<std::size_t>(next.row);
                const auto col = static_cast<std::size_t>(next.col);
                if (!added[row][col])
                {
                    targets.push_back(next);
                    added[row][col] = true;
                }
            }
        }
    }
    return targets;
}

// ------------------------------------------------------------
// מקרב שומרת לאזור שמירה או מזיז אותה בתוכו.
Location Controller::chooseGuardStep(const Monster& monster,
    const std::vector<std::vector<int>>& patrolDistances) const
{
    if (distanceAt(patrolDistances, monster.position) != 0)
    {
        return chooseMonsterStep(monster.position, patrolDistances);
    }

    const auto [row, col] = monster.heading;
    // בתוך אזור השמירה ממשיכים לנוע בין משבצות שמותר לעמוד בהן.
    const Location turns[] = {
        {row, col}, {col, -row}, {-col, row}, {-row, -col}
    };

    for (const Location& direction : turns)
    {
        const Location next{monster.position.row + direction.row,
                            monster.position.col + direction.col};
        if (m_board.canMoveTo(next) && distanceAt(patrolDistances, next) == 0)
        {
            return next;
        }
    }
    return monster.position;
}

// ------------------------------------------------------------
// מנסה להציב את המאגפת לפני הדיגר לפי כיוון תנועתו.
Location Controller::chooseAmbushStep(
    const Location& monster, const Location& player,
    const Location& playerHeading,
    const std::vector<std::vector<int>>& playerDistances) const
{
    // מנסים להגיע לפני הדיגר לפי הכיוון האחרון שבו התקדם.
    const auto [row, col] = playerHeading;
    for (int ahead = AMBUSH_DISTANCE; ahead > 0; --ahead)
    {
        const Location target{player.row + ahead * row,
                              player.col + ahead * col};
        if (m_board.canMoveTo(target))
        {
            const auto distances = buildDistanceMap({target});
            if (distanceAt(distances, monster) != UNREACHABLE)
            {
                return chooseMonsterStep(monster, distances);
            }
        }
    }
    return chooseMonsterStep(monster, playerDistances);
}

// ------------------------------------------------------------
// מזיז כל מפלצת לפי תפקידה ומדווח אם הדיגר נתפס.
bool Controller::moveMonsters(const Location& player, const Location& playerHeading)
{
    if (m_monsters.empty())
    {
        return false;
    }
    const auto playerDistances = buildDistanceMap({player});
    std::vector<std::vector<int>> patrolDistances;
    if (m_monsters.size() > 1)
    {
        patrolDistances = buildDistanceMap(guardTargets(), true);
    }

    // הראשונה רודפת, האחרונה מאגפת כשיש לפחות שלוש, והשאר שומרות.
    const auto ambusher = m_monsters.size() >= 3
        ? m_monsters.size() - 1 : m_monsters.size();
    for (std::size_t i = 0; i < m_monsters.size(); ++i)
    {
        Monster& monster = m_monsters[i];
        const Location before = monster.position;
        if (i == 0)
        {
            monster.position = chooseMonsterStep(before, playerDistances);
        }
        else if (i == ambusher)
        {
            monster.position = chooseAmbushStep(
                before, player, playerHeading, playerDistances);
        }
        else
        {
            monster.position = chooseGuardStep(monster, patrolDistances);
        }

        if (before != monster.position)
        {
            monster.heading = {monster.position.row - before.row,
                               monster.position.col - before.col};
        }
        if (monster.position == player)
        {
            return true;
        }
    }
    return false;
}
} // namespace digger
