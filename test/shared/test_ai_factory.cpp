#include <boost/test/unit_test.hpp>

#include <vector>
#include <memory>

#include "ai/AIFactory.h"
#include "ai/AILevel.h"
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