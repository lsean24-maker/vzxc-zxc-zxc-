#include "Player.h"

// deterministic internal RNG (same system used in code.cpp)
static int lcg_step(int &state) {
    state = (1103515245 * state + 12345) & 0x7fffffff;
    return state;
}

bool observeBernoulli(double p, int seed) {
    if (p <= 0) return false;
    if (p >= 1) return true;
    int s = seed;
    int r = lcg_step(s) % 1000000;
    int threshold = (int)(p * 1000000.0);
    return r < threshold;
}

int observeUniformInt(int a, int b, int seed) {
    if (a > b) return a;
    int s = seed;
    int r = lcg_step(s);
    return a + (r % (b - a + 1));
}

Player::Player() {}

Player::Player(std::string name,
               PlayerPosition position,
               std::string team_name,
               int jersey_number,
               int rating)
{
    m_name = name;
    m_position = position;
    m_team_name = team_name;
    m_jersey_number = jersey_number;
    m_rating = rating;
    m_game_stats = {0,0,0,0,0,0};
}

bool Player::execPassingPlay(Player* receiver, Scoreboard* scoreboard, int seed)
{
    m_game_stats.num_pass_attempts++;

    // probability QB + Receiver influence
    double p = (m_rating + receiver->m_rating) / 300.0;
    if (p < 0) p = 0;
    if (p > 1) p = 1;

    bool success = observeBernoulli(p, seed);
    if (!success) {
        return false;
    }

    m_game_stats.num_pass_completions++;

    int yards = observeUniformInt(1, 10, seed + 7);
    m_game_stats.yards_passing += yards;
    receiver->m_game_stats.yards_passing += yards;

    scoreboard->yards_to_go -= yards;

    if (scoreboard->yards_to_go <= 0) {
        m_game_stats.num_touchdowns++;
        receiver->m_game_stats.num_touchdowns++;
        return true;
    }

    return false;
}

bool Player::execRushingPlay(Player* back, Scoreboard* scoreboard, int seed)
{
    back->m_game_stats.num_rush_attempts++;

    double p = (m_rating + back->m_rating) / 300.0;
    if (p < 0) p = 0;
    if (p > 1) p = 1;

    bool success = observeBernoulli(p, seed);
    if (!success) {
        return false;
    }

    int yards = observeUniformInt(1, 5, seed + 11);
    back->m_game_stats.yards_rushing += yards;

    scoreboard->yards_to_go -= yards;

    if (scoreboard->yards_to_go <= 0) {
        back->m_game_stats.num_touchdowns++;
        return true;
    }

    return false;
}


