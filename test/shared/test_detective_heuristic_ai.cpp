//
// Created by eya on 12/28/26.
//
#include <boost/test/unit_test.hpp>

#include <algorithm>
#include <iostream>
#include <memory>
#include <unordered_map>
#include <vector>

#include "../../src/shared/ai/AIFactory.h"
#include "../../src/shared/ai/DetectiveHeuristicAI.h"
#include "../../src/shared/ai/RandomAI.h"
#include "../../src/shared/ai/PathFinder.h"
#include "../../src/shared/engine/Engine.h"
#include "../../src/shared/engine/Rules.h"
#include "../../src/shared/engine/StartCommand.h"
#include "../../src/shared/state/MrX.h"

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

// Plays a full game with a random Mister X.
// Detectives are played by DetectiveHeuristicAI (heuristic = true) or by RandomAI (false).
// Returns true if the detectives win.
static bool playGame(bool heuristic, unsigned int seed)
{
    Engine eng;
    setupGame(eng, seed);
    ai::DetectiveHeuristicAI smart(eng.getState(), seed);
    ai::RandomAI random(eng.getState(), seed + 1000);

    int safety = 0;
    while (!Rules::isGameOver(eng.getState()) && safety < 2000)
    {
        safety++;
        int p = eng.getCurrentPlayerIndex();
        unsigned int before = eng.getRecord().size();

        if (p != 0 && heuristic)
            eng.addCommand(smart.run(eng, p));
        else
            eng.addCommand(random.run(eng, p));
        eng.update();

        if (eng.getRecord().size() == before)
            break;                                  // refused move: should not happen
    }
    return Rules::getWinner(eng.getState()) == DETECTIVES;
}

// The factory creates a DetectiveHeuristicAI for a detective with the HEURISTIC level
BOOST_AUTO_TEST_CASE(TestFactoryCreatesDetectiveHeuristic)
{
    Engine eng;
    setupGame(eng, 1);
    auto ia = ai::AIFactory::create(ai::HEURISTIC, eng.getState(), 1, 1);   // player 1 = detective
    BOOST_CHECK(dynamic_cast<ai::DetectiveHeuristicAI*>(ia.get()) != nullptr);
}

// The detective's move is accepted by the engine
BOOST_AUTO_TEST_CASE(TestDetectiveHeuristicPlaysLegalMove)
{
    Engine eng;
    setupGame(eng, 42);
    ai::RandomAI random(eng.getState(), 42);
    ai::DetectiveHeuristicAI ia(eng.getState(), 42);

    eng.addCommand(random.run(eng, 0));             // Mister X plays first
    eng.update();

    unsigned int before = eng.getRecord().size();
    eng.addCommand(ia.run(eng, 1));                 // then detective 1
    eng.update();

    BOOST_CHECK_EQUAL(eng.getRecord().size(), before + 1);
}

// Once Mister X has been seen, the detective gets as close as possible to his last known position
BOOST_AUTO_TEST_CASE(TestDetectiveHeuristicChasesLastKnownPosition)
{
    for (unsigned int seed = 1; seed <= 20; seed++)
    {
        Engine eng;
        setupGame(eng, seed);
        state::GameState& game = eng.getState();

        ai::RandomAI random(game, seed);
        eng.addCommand(random.run(eng, 0));         // Mister X plays first
        eng.update();

        // We pretend Mister X has just been revealed at his current position
        auto* mrx = dynamic_cast<state::MrX*>(game.getPlayers()[0]);
        int target = mrx->getCurrentStationId();
        mrx->setLastKnownStationId(target);

        ai::PathFinder pathFinder(game.getBoard());
        std::unordered_map<int, int> dist = pathFinder.getDistances(target);

        int bestPossible = 1000;
        for (const auto& m : Rules::getLegalMoves(game, 1))
            bestPossible = std::min(bestPossible, dist[m.first]);

        ai::DetectiveHeuristicAI ia(game, seed);
        eng.addCommand(ia.run(eng, 1));
        eng.update();

        BOOST_CHECK_EQUAL(dist[game.getPlayers()[1]->getCurrentStationId()], bestPossible);
    }
}

// Over 50 games, heuristic detectives catch a random Mister X at least as often as random detectives
BOOST_AUTO_TEST_CASE(TestDetectiveHeuristicBetterThanRandom)
{
    const int NB_GAMES = 50;
    int heuristicWins = 0, randomWins = 0;

    for (int seed = 1; seed <= NB_GAMES; seed++)
    {
        if (playGame(true, seed))  heuristicWins++;
        if (playGame(false, seed)) randomWins++;
    }

    std::cout << "Detectives heuristic : " << heuristicWins << "/" << NB_GAMES << " wins" << std::endl;
    std::cout << "Detectives random    : " << randomWins    << "/" << NB_GAMES << " wins" << std::endl;

    BOOST_CHECK(heuristicWins >= randomWins);
}