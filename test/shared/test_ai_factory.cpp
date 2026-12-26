#include <boost/test/unit_test.hpp>

#include <iostream>
#include <vector>
#include <memory>

#include "ai/AIFactory.h"
#include "ai/AILevel.h"
#include "ai/MrXAdvancedAI.h"
#include "ai/RandomAI.h"
#include "engine/Engine.h"
#include "engine/Rules.h"
#include "engine/StartCommand.h"

namespace {
    // Moteur prêt : tour 0 joué, Mister X est le joueur courant
    void startEngine(engine::Engine& engine, unsigned int seed)
    {
        engine.init();
        const int nbPlayers = static_cast<int>(engine.getState().getPlayers().size());
        const std::vector<int> starts = engine::Rules::drawStartStations(nbPlayers, seed);
        for (int i = 0; i < nbPlayers; i++)
        {
            engine.addCommand(std::make_unique<engine::StartCommand>(i, starts[i]));
            engine.update();
        }
    }
}

BOOST_AUTO_TEST_CASE(TestAIFactoryHumanHasNoController)
{
    engine::Engine engine;
    engine.init();

    BOOST_CHECK(ai::AIFactory::create(ai::HUMAN, engine.getState(), 1, 0) == nullptr);
}

BOOST_AUTO_TEST_CASE(TestAIFactoryCreatesControllerForEveryAILevel)
{
    engine::Engine engine;
    engine.init();

    BOOST_CHECK(ai::AIFactory::create(ai::RANDOM, engine.getState(), 1, 0) != nullptr);
    BOOST_CHECK(ai::AIFactory::create(ai::HEURISTIC, engine.getState(), 1, 0) != nullptr);
    BOOST_CHECK(ai::AIFactory::create(ai::ADVANCED, engine.getState(), 1, 0) != nullptr);
}

BOOST_AUTO_TEST_CASE(TestAdvancedFactoryUsesMrXAdvancedAIOnlyForMrX)
{
    engine::Engine engine;
    engine.init();

    auto mrX = ai::AIFactory::create(ai::ADVANCED, engine.getState(), 1, 0);
    auto detective = ai::AIFactory::create(ai::ADVANCED, engine.getState(), 1, 1);

    BOOST_REQUIRE(mrX != nullptr);
    BOOST_REQUIRE(detective != nullptr);
    BOOST_CHECK(dynamic_cast<ai::MrXAdvancedAI*>(mrX.get()) != nullptr);
    BOOST_CHECK(dynamic_cast<ai::RandomAI*>(detective.get()) != nullptr);
}

BOOST_AUTO_TEST_CASE(TestAIFactoryControllerPlaysAcceptedMove)
{
    engine::Engine engine;
    startEngine(engine, 42);

    auto controller = ai::AIFactory::create(ai::RANDOM, engine.getState(), 7, 0);
    BOOST_REQUIRE(controller != nullptr);

    const auto before = engine.getRecord().size();
    engine.addCommand(controller->run(engine, engine.getCurrentPlayerIndex()));
    engine.update();

    BOOST_CHECK_GT(engine.getRecord().size(), before);
}

BOOST_AUTO_TEST_CASE(TestAIFactorySameSeedGivesSameFirstMove)
{
    engine::Engine engine;
    startEngine(engine, 42);

    auto first = ai::AIFactory::create(ai::RANDOM, engine.getState(), 123, 0);
    auto second = ai::AIFactory::create(ai::RANDOM, engine.getState(), 123, 0);
    BOOST_REQUIRE(first != nullptr);
    BOOST_REQUIRE(second != nullptr);

    BOOST_CHECK(first->run(engine, 0)->serialize() == second->run(engine, 0)->serialize());
}

BOOST_AUTO_TEST_CASE(TestAIFactoryControllersPlayWholeGame)
{
    engine::Engine engine;
    startEngine(engine, 42);
    const int nbPlayers = static_cast<int>(engine.getState().getPlayers().size());

    // Un contrôleur par joueur, comme dans le main (seed + i)
    std::vector<std::unique_ptr<ai::AI>> controllers;
    for (int i = 0; i < nbPlayers; i++)
        controllers.push_back(ai::AIFactory::create(ai::RANDOM, engine.getState(), 100 + i, i));

    bool refused = false;
    while (!engine::Rules::isGameOver(engine.getState()) && !refused)
    {
        const int player = engine.getCurrentPlayerIndex();
        const auto before = engine.getRecord().size();
        engine.addCommand(controllers[player]->run(engine, player));
        engine.update();
        refused = engine.getRecord().size() == before;
    }

    BOOST_CHECK(!refused);
    BOOST_CHECK(engine::Rules::isGameOver(engine.getState()));
}

BOOST_AUTO_TEST_CASE(TestAdvancedFactoryControllersPlayWholeGame)
{
    engine::Engine engine;
    startEngine(engine, 42);
    const int nbPlayers = static_cast<int>(engine.getState().getPlayers().size());

    std::vector<std::unique_ptr<ai::AI>> controllers;
    for (int player = 0; player < nbPlayers; ++player)
        controllers.push_back(ai::AIFactory::create(ai::ADVANCED,
                                                   engine.getState(),
                                                   100 + player,
                                                   player));

    BOOST_REQUIRE(dynamic_cast<ai::MrXAdvancedAI*>(controllers[0].get()) != nullptr);
    for (int player = 1; player < nbPlayers; ++player)
        BOOST_REQUIRE(dynamic_cast<ai::RandomAI*>(controllers[player].get()) != nullptr);

    bool refused = false;
    int safety = 0;
    while (!engine::Rules::isGameOver(engine.getState()) && !refused && safety++ < 1000)
    {
        const int player = engine.getCurrentPlayerIndex();
        const auto before = engine.getRecord().size();
        engine.addCommand(controllers[player]->run(engine, player));
        engine.update();
        refused = engine.getRecord().size() == before;
    }

    BOOST_CHECK_MESSAGE(!refused, "an AI command was refused");
    BOOST_CHECK_MESSAGE(safety < 1000, "the game did not terminate within the safety limit");
    BOOST_CHECK(engine::Rules::isGameOver(engine.getState()));
    BOOST_CHECK(engine::Rules::getWinner(engine.getState()) != engine::NONE);
}

BOOST_AUTO_TEST_CASE(TestAdvancedMrXAgainstRandomMrXAcrossSeeds)
{
    constexpr unsigned int gameCount = 20;
    int advancedMrXWins = 0;
    int randomMrXWins = 0;
    int advancedDetectiveWins = 0;
    int randomDetectiveWins = 0;

    for (unsigned int seed = 1; seed <= gameCount; ++seed)
    {
        for (int advanced : {1, 0})
        {
            engine::Engine game;
            startEngine(game, seed);
            const int playerCount = static_cast<int>(game.getState().getPlayers().size());

            std::vector<std::unique_ptr<ai::AI>> controllers;
            for (int player = 0; player < playerCount; ++player)
            {
                const ai::AILevel level = player == 0 && advanced ? ai::ADVANCED : ai::RANDOM;
                controllers.push_back(ai::AIFactory::create(
                    level, game.getState(), seed * 100 + player, player));
            }

            bool refused = false;
            int safety = 0;
            while (!engine::Rules::isGameOver(game.getState()) && !refused && safety++ < 1000)
            {
                const int player = game.getCurrentPlayerIndex();
                const auto before = game.getRecord().size();
                game.addCommand(controllers[player]->run(game, player));
                game.update();
                refused = game.getRecord().size() == before;
            }

            BOOST_REQUIRE_MESSAGE(!refused, "a command was refused for seed " << seed);
            BOOST_REQUIRE_MESSAGE(safety < 1000, "game exceeded safety limit for seed " << seed);
            BOOST_REQUIRE(engine::Rules::isGameOver(game.getState()));
            const engine::Winner winner = engine::Rules::getWinner(game.getState());
            if (advanced)
            {
                advancedMrXWins += winner == engine::MRX;
                advancedDetectiveWins += winner == engine::DETECTIVES;
            }
            else
            {
                randomMrXWins += winner == engine::MRX;
                randomDetectiveWins += winner == engine::DETECTIVES;
            }
        }
    }

    std::cout << "MrXAdvancedAI vs RandomAI over " << gameCount << " seeds: Mr X "
              << advancedMrXWins << " wins, detectives " << advancedDetectiveWins
              << "; RandomAI vs RandomAI: Mr X " << randomMrXWins
              << " wins, detectives " << randomDetectiveWins << std::endl;
}
