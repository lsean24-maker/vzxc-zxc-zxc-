#include "Team.h"
#include <sstream>
#include <iostream>
#include <fstream>
#include <iomanip>

// ---- helper for position selection ----
static Player* pickByPosition(std::vector<Player>& roster,
                              PlayerPosition pos,
                              int seed)
{
    std::vector<Player*> pool;

    for (auto& p : roster)
        if (p.m_position == pos)
            pool.push_back(&p);

    if (pool.empty())
        return nullptr;

    int idx = observeUniformInt(0, (int)pool.size() - 1, seed);
    return pool[idx];
}

// -----------------------------------------------------
//                CONSTRUCTORS
// -----------------------------------------------------

Team::Team() {}

Team::Team(std::string name)
    : m_name(std::move(name))
{
    std::ifstream fin("teams/" + m_name + ".csv");
    if (fin)
        loadTeam(fin);
}

// -----------------------------------------------------
//                GETTERS / SETTERS
// -----------------------------------------------------

std::string Team::getName() {
    return m_name;
}

void Team::setName(std::string name) {
    m_name = std::move(name);
}

// -----------------------------------------------------
//         CALCULATE PLAY PROBABILITY
// -----------------------------------------------------

double Team::calcPlayProb()
{
    int passTotal = 0, rushTotal = 0;
    int passCount = 0, rushCount = 0;

    for (auto& p : m_roster)
    {
        if (p.m_position == PlayerPosition::QB ||
            p.m_position == PlayerPosition::WR)
        {
            passTotal += p.m_rating;
            passCount++;
        }

        if (p.m_position == PlayerPosition::RB ||
            p.m_position == PlayerPosition::TE)
        {
            rushTotal += p.m_rating;
            rushCount++;
        }
    }

    double avgP = passCount ? passTotal / double(passCount) : 0.0;
    double avgR = rushCount ? rushTotal / double(rushCount) : 0.0;
    double total = avgP + avgR;

    return (total > 0) ? (avgP / total) : 0.5;
}

// -----------------------------------------------------
//                   PLAYER SELECTORS
// -----------------------------------------------------

Player* Team::getQB()
{
    for (auto& p : m_roster)
        if (p.m_position == PlayerPosition::QB)
            return &p;

    return nullptr;
}

Player* Team::getPlayer(Play play, int seed)
{
    if (play == Play::PASSING)
    {
        Player* wr = pickByPosition(m_roster, PlayerPosition::WR, seed + 3);
        if (wr) return wr;

        Player* te = pickByPosition(m_roster, PlayerPosition::TE, seed + 5);
        if (te) return te;

        return getQB();
    }
    else // rushing
    {
        Player* rb = pickByPosition(m_roster, PlayerPosition::RB, seed + 2);
        if (rb) return rb;

        Player* te = pickByPosition(m_roster, PlayerPosition::TE, seed + 8);
        if (te) return te;

        return getQB();
    }
}

// -----------------------------------------------------
//                 SIMULATE POSSESSION
// -----------------------------------------------------

void Team::simulatePossession(Scoreboard* sb)
{
    if (!sb) return;

    Player* qb = getQB();
    if (!qb) return;

    sb->yards_to_go = 10;

    for (int down = 1; down <= 4; down++)
    {
        sb->current_down = down;

        double prob = calcPlayProb();
        bool isPass = observeBernoulli(prob, 31 * down);

        if (isPass)
        {
            Player* recv = getPlayer(Play::PASSING, down * 17);
            if (!recv) recv = qb;

            bool td = qb->execPassingPlay(recv, sb, 101 * down);
            if (td) return;
        }
        else
        {
            Player* runner = getPlayer(Play::RUSHING, down * 13);
            if (!runner) runner = qb;

            bool td = qb->execRushingPlay(runner, sb, 151 * down);
            if (td) return;
        }

        if (sb->yards_to_go <= 0)
            return;
    }
}

// -----------------------------------------------------
//                    LOAD TEAM
// -----------------------------------------------------

void Team::loadTeam(std::ifstream& fin)
{
    m_roster.clear();
    std::string line;

    while (std::getline(fin, line))
    {
        if (line.empty())
            continue;

        std::stringstream ss(line);
        std::string name, posStr;
        int jersey, rating;

        std::getline(ss, name, ',');
        std::getline(ss, posStr, ',');
        ss >> jersey;
        ss.ignore(1);
        ss >> rating;

        PlayerPosition pos = PlayerPosition::NUM_POSITIONS;

        if (posStr == "QB") pos = PlayerPosition::QB;
        else if (posStr == "RB") pos = PlayerPosition::RB;
        else if (posStr == "WR") pos = PlayerPosition::WR;
        else if (posStr == "TE") pos = PlayerPosition::TE;

        m_roster.emplace_back(name, pos, m_name, jersey, rating);
    }
}

// -----------------------------------------------------
//               CHOOSE OPPONENT
// -----------------------------------------------------

std::string Team::chooseOpponent(std::vector<std::string>& names, int seed)
{
    std::vector<std::string> opts;

    for (auto& n : names)
        if (n != m_name)
            opts.push_back(n);

    if (opts.empty())
        return m_name;

    int idx = observeUniformInt(0, (int)opts.size() - 1, seed);
    return opts[idx];
}

// -----------------------------------------------------
//            DISPLAY PLAYERS (ROSTER)
// -----------------------------------------------------

Error Team::displayPlayers() const
{
    if (m_roster.empty())
        return Error::MISSING;

    for (auto& p : m_roster)
        std::cout << p.m_name << " " << p.m_jersey_number << "\n";

    return Error::SUCCESS;
}

// -----------------------------------------------------
//                 ADD PLAYER
// -----------------------------------------------------

Error Team::addPlayer(const std::string& name,
                      const std::string& posStr,
                      int jersey,
                      int rating)
{
    PlayerPosition pos;

    if (posStr == "QB") pos = PlayerPosition::QB;
    else if (posStr == "RB") pos = PlayerPosition::RB;
    else if (posStr == "WR") pos = PlayerPosition::WR;
    else if (posStr == "TE") pos = PlayerPosition::TE;
    else return Error::INVALID;

    if (jersey <= 0 || rating < 0)
        return Error::INVALID;

    for (auto& p : m_roster)
        if (p.m_jersey_number == jersey)
            return Error::UNAVAILABLE;

    m_roster.emplace_back(name, pos, m_name, jersey, rating);

    std::ofstream fout("teams/" + m_name + ".csv", std::ios::app);
    fout << "\n" << name << "," << posStr << "," << jersey << "," << rating;

    return Error::SUCCESS;
}

// -----------------------------------------------------
//                DISPLAY TEAM STATS
// -----------------------------------------------------

void Team::displayTeamStats() const
{
    for (auto& p : m_roster)
        std::cout << p.m_name << " TD: "
                  << p.m_game_stats.num_touchdowns << "\n";
}

