#ifndef BOOST_TEST_MODULE
#define BOOST_TEST_MODULE SharedTest
#endif
#ifndef BOOST_TEST_DYN_LINK
#define BOOST_TEST_DYN_LINK
#endif

#include <boost/test/unit_test.hpp>

#include "../../src/shared/state/GameState.h"
#include "../../src/shared/state/MrX.h"
#include "../../src/shared/state/Detective.h"

using namespace ::state;

BOOST_AUTO_TEST_CASE(TestGameConstructor)
{
    const GameState gameState;
    BOOST_CHECK_EQUAL(gameState.getTurn(), 0);   // 0 = placement initial
}

BOOST_AUTO_TEST_CASE(TestGameBoard)
{
    const GameState gameState;
    const Board& b1 = gameState.getBoard();
    const Board& b2 = gameState.getBoard();
    BOOST_CHECK_EQUAL(&b1, &b2);   // même Board renvoyé par référence
}

BOOST_AUTO_TEST_CASE(TestGamePlayers)
{
    const GameState gameState;
    const std::vector<Player*> players = gameState.getPlayers();

    BOOST_REQUIRE_EQUAL(players.size(), 5);
    BOOST_CHECK(dynamic_cast<MrX*>(players[0]) != nullptr);
    BOOST_CHECK_EQUAL(players[0]->getColor(), "white");
    for (int i = 1; i < 5; i++) {
        BOOST_CHECK(dynamic_cast<Detective*>(players[i]) != nullptr);
    }
    BOOST_CHECK_EQUAL(players[1]->getColor(), "blue");
    BOOST_CHECK_EQUAL(players[2]->getColor(), "red");
    BOOST_CHECK_EQUAL(players[3]->getColor(), "green");
    BOOST_CHECK_EQUAL(players[4]->getColor(), "yellow");
}

BOOST_AUTO_TEST_CASE(TestGameDestructor)
{
    auto* gameState = new GameState();
    delete gameState;
}

BOOST_AUTO_TEST_CASE(TestGameInitialPositions)
{
    const GameState gameState;
    const std::vector<Player*> players = gameState.getPlayers();

    BOOST_CHECK_EQUAL(players[0]->getCurrentStationId(), 5);
    BOOST_CHECK_EQUAL(players[1]->getCurrentStationId(), 1);
    BOOST_CHECK_EQUAL(players[2]->getCurrentStationId(), 2);
    BOOST_CHECK_EQUAL(players[3]->getCurrentStationId(), 3);
    BOOST_CHECK_EQUAL(players[4]->getCurrentStationId(), 4);
}

BOOST_AUTO_TEST_CASE(TestGameCurrentPlayer)
{
    const GameState gameState;
    const std::vector<Player*> players = gameState.getPlayers();
    BOOST_CHECK(gameState.getCurrentPlayer() == players.front());
}