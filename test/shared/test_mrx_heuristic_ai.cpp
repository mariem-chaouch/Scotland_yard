//
// Created by eya on 12/17/26.
//
#include <boost/test/unit_test.hpp>

#include <algorithm>
#include <iostream>
#include <memory>
#include <unordered_map>
#include <vector>

#include "../../src/shared/ai/AIFactory.h"
#include "../../src/shared/ai/MrXHeuristicAI.h"
#include "../../src/shared/ai/RandomAI.h"
#include "../../src/shared/ai/PathFinder.h"
#include "../../src/shared/engine/Engine.h"
#include "../../src/shared/engine/Rules.h"
#include "../../src/shared/engine/StartCommand.h"

using namespace engine;

// Prepares a game: init + starting positions (fixed seed)
static void setupGame(Engine& eng, unsigned int seed)
{
    eng.init();
    int nbPlayers = eng.getState().getPlayers().size();
    std::vector<int> starts = Rules::drawStartStations(nbPlayers, seed);
    for (int i = 0; i < nbPlayers; i++)
        eng.addCommand(std::make_unique<StartCommand>(i, starts[i]));
    eng.update();
}

// Distance from a station to the closest detective (Mister X = player 0)
static int nearestDetective(const state::GameState& game, int station)
{
    ai::PathFinder pathFinder(game.getBoard());
    std::unordered_map<int, int> dist = pathFinder.getDistances(station);
    const auto& players = game.getPlayers();

    int nearest = 1000;
    for (unsigned int i = 1; i < players.size(); i++)
    {
        auto it = dist.find(players[i]->getCurrentStationId());
        if (it != dist.end())
            nearest = std::min(nearest, it->second);
    }
    return nearest;
}

// Plays a full game with random detectives.
// Mister X is played by MrXHeuristicAI (heuristic = true) or by RandomAI (false).
// Returns true if Mister X wins.
static bool playGame(bool heuristic, unsigned int seed)
{
    Engine eng;
    setupGame(eng, seed);
    ai::MrXHeuristicAI smart(eng.getState(), seed);
    ai::RandomAI random(eng.getState(), seed + 1000);

    int safety = 0;
    while (!Rules::isGameOver(eng.getState()) && safety < 2000)
    {
        safety++;
        int p = eng.getCurrentPlayerIndex();
        unsigned int before = eng.getRecord().size();

        if (p == 0 && heuristic)
            eng.addCommand(smart.run(eng, p));
        else
            eng.addCommand(random.run(eng, p));
        eng.update();

        if (eng.getRecord().size() == before)
            break;                                  // refused move: should not happen
    }
    return Rules::getWinner(eng.getState()) == MRX;
}

// The factory creates a MrXHeuristicAI for Mister X with the HEURISTIC level
BOOST_AUTO_TEST_CASE(TestFactoryCreatesMrXHeuristic)
{
    Engine eng;
    setupGame(eng, 1);
    auto ia = ai::AIFactory::create(ai::HEURISTIC, eng.getState(), 1, 0);
    BOOST_CHECK(dynamic_cast<ai::MrXHeuristicAI*>(ia.get()) != nullptr);
}

// The move chosen by the heuristic is accepted by the engine
BOOST_AUTO_TEST_CASE(TestMrXHeuristicPlaysLegalMove)
{
    Engine eng;
    setupGame(eng, 42);
    ai::MrXHeuristicAI ia(eng.getState(), 42);

    unsigned int before = eng.getRecord().size();
    eng.addCommand(ia.run(eng, 0));
    eng.update();

    BOOST_CHECK_EQUAL(eng.getRecord().size(), before + 1);
}

// Mister X ends up at least as far from the detectives as the best single move allows
BOOST_AUTO_TEST_CASE(TestMrXHeuristicFleesDetectives)
{
    for (unsigned int seed = 1; seed <= 20; seed++)
    {
        Engine eng;
        setupGame(eng, seed);
        const state::GameState& game = eng.getState();

        int bestPossible = -1;
        for (const auto& m : Rules::getLegalMoves(game, 0))
            bestPossible = std::max(bestPossible, nearestDetective(game, m.first));

        ai::MrXHeuristicAI ia(game, seed);
        eng.addCommand(ia.run(eng, 0));
        eng.update();

        int after = nearestDetective(game, game.getPlayers()[0]->getCurrentStationId());
        BOOST_CHECK_GE(after, bestPossible);
    }
}

// Over 50 games, the heuristic Mister X wins at least as often as a random Mister X
BOOST_AUTO_TEST_CASE(TestMrXHeuristicBetterThanRandom)
{
    const int NB_GAMES = 50;
    int heuristicWins = 0, randomWins = 0;

    for (int seed = 1; seed <= NB_GAMES; seed++)
    {
        if (playGame(true, seed))  heuristicWins++;
        if (playGame(false, seed)) randomWins++;
    }

    std::cout << "Mister X heuristic : " << heuristicWins << "/" << NB_GAMES << " wins" << std::endl;
    std::cout << "Mister X random    : " << randomWins    << "/" << NB_GAMES << " wins" << std::endl;

    BOOST_CHECK(heuristicWins >= randomWins);
}
