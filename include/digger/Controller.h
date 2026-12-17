#pragma once

#include "digger/Stage.h"
#include <random>

namespace digger {
enum class Move { Up, Down, Left, Right, Wait };
enum class Outcome { Playing, Caught, Won, Lost };
enum class Gift { None, Points20, Points50, Life1, Life2, Empty };

class Controller
{
public:
    explicit Controller(const ::Board& board);
    void takeTurn(Move move);
    const Stage& stage() const { return m_board; }
    template<class Draw> void forEachMonster(Draw draw) const
    {
        for (const auto& monster : m_monsters) draw(monster.position);
    }
    Location player() const { return m_player; }
    int lives() const { return m_lives; }
    int score() const { return m_score; }
    int diamondsCollected() const { return m_diamondsCollected; }
    Outcome outcome() const { return m_outcome; }
    Gift lastGift() const { return m_lastGift; }

private:
    struct Monster
    {
        Location position;
        Location heading;
    };
    static constexpr Location DEFAULT_DIRECTION{0, 1};
    static constexpr int STARTING_LIVES = 3;
    Stage m_board;
    Location m_player;
    Location m_playerHeading = DEFAULT_DIRECTION;
    std::vector<Monster> m_monsters;
    int m_lives = STARTING_LIVES;
    int m_score = 0;
    int m_diamondsCollected = 0;
    Outcome m_outcome = Outcome::Playing;
    Gift m_lastGift = Gift::None;
    std::mt19937 m_rng{std::random_device{}()};

    bool hasMonsterAt(const Location& location) const;
    void resetMonsters();
    std::vector<std::vector<int>> buildDistanceMap(
        const std::vector<Location>& targets, bool avoidDiamonds = false) const;
    Location chooseMonsterStep(const Location& monster,
        const std::vector<std::vector<int>>& distances) const;
    std::vector<Location> guardTargets() const;
    Location chooseGuardStep(const Monster& monster,
        const std::vector<std::vector<int>>& patrolDistances) const;
    Location chooseAmbushStep(const Location& monster, const Location& player,
        const Location& playerHeading,
        const std::vector<std::vector<int>>& playerDistances) const;
    bool moveMonsters(const Location& player, const Location& playerHeading);
    void finishLevel();
    void openGift();
};
} // namespace digger
