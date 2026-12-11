#include <boost/test/unit_test.hpp>
#include "../../src/shared/ai/RandomAI.h"
#include "../../src/shared/engine/Engine.h"
#include "../../src/shared/engine/Rules.h"
#include "../../src/shared/engine/StartCommand.h"
#include "../../src/shared/engine/PassCommand.h"
#include "../../src/shared/engine/MoveCommand.h"
#include "../../src/shared/engine/DoubleMoveCommand.h"
#include "../../src/shared/state/MrX.h"

static void placeAll(engine::Engine& e, unsigned int seed = 1234)
{
    e.init();
    const int nbOfPlayers = (int) e.getState().getPlayers().size();
    auto starts = engine::Rules::drawStartStations(nbOfPlayers, seed);
    for (int playerId = 0; playerId < nbOfPlayers; ++playerId)
    {
        e.addCommand(std::make_unique<engine::StartCommand>(playerId, starts[playerId]));
        e.update();
    }
}

// 1. La commande renvoyée est acceptée par le moteur
BOOST_AUTO_TEST_CASE(TestRandomAIReturnsAcceptedCommand)
{
    engine::Engine e;
    placeAll(e);
    ai::RandomAI ai(e.getState(), 42);

    auto cmd = ai.run(e, 0);
    BOOST_REQUIRE(cmd != nullptr);
    BOOST_CHECK_EQUAL(cmd->getPlayerId(), 0);
    BOOST_CHECK(cmd->getCommandType() == engine::MOVE
             || cmd->getCommandType() == engine::DOUBLE_MOVE);

    const auto before = e.getRecord().size();
    e.addCommand(std::move(cmd));
    e.update();
    BOOST_CHECK_EQUAL(e.getRecord().size(), before + 1);
}

// 2. Même graine, même commande (reproductibilité)
BOOST_AUTO_TEST_CASE(TestRandomAISameSeedSameCommand)
{
    engine::Engine e1, e2;
    placeAll(e1, 99);
    placeAll(e2, 99);
    ai::RandomAI ai1(e1.getState(), 7), ai2(e2.getState(), 7);

    BOOST_CHECK(ai1.run(e1, 0)->serialize() == ai2.run(e2, 0)->serialize());
}

// 3. Un détective ne joue jamais de coup double
BOOST_AUTO_TEST_CASE(TestRandomAIDetectiveNeverDoubles)
{
    engine::Engine e;
    placeAll(e);
    ai::RandomAI ai(e.getState(), 1);

    for (int i = 0; i < 50; ++i)
    {
        auto cmd = ai.run(e, 1);
        BOOST_REQUIRE(cmd != nullptr);
        BOOST_CHECK(cmd->getCommandType() != engine::DOUBLE_MOVE);
    }
}

// 4. Aucun coup possible (tour 0, pas placé) : l'IA passe
BOOST_AUTO_TEST_CASE(TestRandomAIPassesWhenNoMove)
{
    engine::Engine e;
    e.init();                                   // stations à 0 : aucun coup légal
    ai::RandomAI ai(e.getState(), 1);

    auto cmd = ai.run(e, 0);
    BOOST_REQUIRE(cmd != nullptr);
    BOOST_CHECK(cmd->getCommandType() == engine::PASS);
}

// 5. Parties complètes : aucun coup refusé, un gagnant à la fin
static engine::Winner playFullGame(unsigned int seed)
{
    engine::Engine e;
    placeAll(e, seed);
    const int nb = (int) e.getState().getPlayers().size();

    std::vector<std::unique_ptr<ai::RandomAI>> ais;
    for (int i = 0; i < nb; ++i)
        ais.push_back(std::make_unique<ai::RandomAI>(e.getState(), seed + i));

    int safety = 0;
    while (!engine::Rules::isGameOver(e.getState()) && safety++ < 1000)
    {
        const int p = e.getCurrentPlayerIndex();
        const auto before = e.getRecord().size();
        e.addCommand(ais[p]->run(e, p));
        e.update();
        BOOST_REQUIRE_MESSAGE(e.getRecord().size() > before, "coup refusé, seed " << seed);
    }
    return engine::Rules::getWinner(e.getState());
}

BOOST_AUTO_TEST_CASE(TestRandomAIFullGames)
{
    for (unsigned int seed = 1; seed <= 30; ++seed)
        BOOST_CHECK(playFullGame(seed) != engine::NONE);
}

// 6. Coups doubles dans Rules
BOOST_AUTO_TEST_CASE(TestLegalDoubleMoves)
{
    engine::Engine e;
    placeAll(e);

    BOOST_CHECK(!engine::Rules::getLegalDoubleMoves(e.getState(), 0).empty());
    BOOST_CHECK(engine::Rules::getLegalDoubleMoves(e.getState(), 1).empty());   // détective
    BOOST_CHECK(engine::Rules::getLegalDoubleMoves(e.getState(), 42).empty());  // inconnu
}