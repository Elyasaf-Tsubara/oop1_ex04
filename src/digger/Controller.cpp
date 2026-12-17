// Exercise 2 turn rules, driven by the editor's keyboard events.
#include "digger/Controller.h"

namespace digger {
namespace {
constexpr int DIAMOND_POINTS = 15;
constexpr int LEVEL_BONUS = 20;
}

Controller::Controller(const ::Board& board)
    : m_board(board), m_player(m_board.getPlayerStart())
{
    resetMonsters();
    if (m_board.getRemainingDiamonds() == 0)
        finishLevel();
}

void Controller::takeTurn(Move move)
{
    m_lastGift = Gift::None;
    if (m_outcome == Outcome::Won || m_outcome == Outcome::Lost)
        return;
    m_outcome = Outcome::Playing;

    Location next = m_player;
    switch (move)
    {
    case Move::Up:    --next.row; break;
    case Move::Down:  ++next.row; break;
    case Move::Left:  --next.col; break;
    case Move::Right: ++next.col; break;
    case Move::Wait:              break;
    }

    if (next != m_player && m_board.tryEnterForPlayer(next))
    {
        m_playerHeading = {next.row - m_player.row, next.col - m_player.col};
        m_player = next;
        if (m_board.collectGift(m_player)) openGift();
        if (m_board.collectDiamond(m_player))
        {
            ++m_diamondsCollected;
            m_score += DIAMOND_POINTS;
        }
    }

    // A Digger collision is checked before the monsters take their turn.
    const bool caught = hasMonsterAt(m_player)
        || (m_board.getRemainingDiamonds() > 0
            && moveMonsters(m_player, m_playerHeading));
    if (caught)
    {
        if (--m_lives == 0)
        {
            m_outcome = Outcome::Lost;
            return;
        }
        // Only the characters reset; collected diamonds stay collected.
        m_player = m_board.getPlayerStart();
        m_playerHeading = DEFAULT_DIRECTION;
        resetMonsters();
        m_outcome = Outcome::Caught;
    }

    if (m_board.getRemainingDiamonds() == 0)
        finishLevel();
}

// Each collected box is rolled once. Larger rewards are less common.
void Controller::openGift()
{
    const int draw = std::uniform_int_distribution<int>(0, 99)(m_rng);
    if (draw < 40) {
        m_lastGift = Gift::Points20;
        m_score += 20;
    } else if (draw < 55) {
        m_lastGift = Gift::Points50;
        m_score += 50;
    } else if (draw < 80) {
        m_lastGift = Gift::Life1;
        ++m_lives;
    } else if (draw < 90) {
        m_lastGift = Gift::Life2;
        m_lives += 2;
    } else {
        m_lastGift = Gift::Empty;
    }
}

void Controller::finishLevel()
{
    m_score += LEVEL_BONUS;
    m_outcome = Outcome::Won;
}
} // namespace digger
