#include <boost/test/unit_test.hpp>

#include "../../src/client/render/Scene.h"
#include "../../src/client/render/BoardLayer.h"
#include "../../src/client/render/PlayersLayer.h"
#include "../../src/client/render/InfoLayer.h"
#include "../../src/client/render/MainMenuLayer.h"

#include "../../src/shared/state/GameState.h"
#include "../../src/shared/engine/Engine.h"
#include "../../src/shared/state/Observer.h"
#include "engine/StartCommand.h"
#include "state/MrX.h"

using namespace render;
using namespace state;

// Tour 0 : chaque joueur se place avec une StartCommand (comme dans main.cpp)
static void placeAll(engine::Engine& engine, unsigned int seed = 1234)
{
    engine.init();
    const int nb = (int) engine.getState().getPlayers().size();
    std::vector<int> starts = engine::Rules::drawStartStations(nb, seed);
    for (int i = 0; i < nb; ++i)
    {
        engine.addCommand(std::make_unique<engine::StartCommand>(i, starts[i]));
        engine.update();
    }
}

// Remove observers before destroying the scene
static void unregisterObservers(Scene& scene)
{
    for (auto& layer : scene.layers)
    {
        if (auto* observer =
            dynamic_cast<Observer*>(layer.get()))
        {
            scene.gameState.removeObserver(observer);
        }
    }
}

BOOST_AUTO_TEST_CASE(TestSceneConstruction)
{
    engine::Engine engine;
    Scene scene(engine);

    BOOST_CHECK(scene.window.isOpen());

    BOOST_REQUIRE_EQUAL(scene.layers.size(), 1);

    BOOST_CHECK(
        dynamic_cast<MainMenuLayer*>(
            scene.layers[0].get()) != nullptr
    );
}

BOOST_AUTO_TEST_CASE(TestSceneInitialization)
{
    engine::Engine engine;
    Scene scene(engine);

    BOOST_CHECK_NO_THROW(scene.initScene());
}

BOOST_AUTO_TEST_CASE(TestSceneDrawFrame)
{
    engine::Engine engine;
    Scene scene(engine);

    BOOST_REQUIRE_NO_THROW(scene.initScene());

    BOOST_CHECK_NO_THROW(scene.drawScene());
}

BOOST_AUTO_TEST_CASE(TestSceneRunReturnsWhenWindowIsClosed)
{
    engine::Engine engine;
    Scene scene(engine);

    scene.window.close();

    BOOST_CHECK_NO_THROW(scene.runScene());

    BOOST_CHECK(!scene.window.isOpen());
}

BOOST_AUTO_TEST_CASE(TestSceneStartGame)
{
    engine::Engine engine;
    Scene scene(engine);

    BOOST_REQUIRE_NO_THROW(scene.startGame());

    unregisterObservers(scene);

    BOOST_REQUIRE_EQUAL(scene.layers.size(), 4);

    BOOST_CHECK(
        dynamic_cast<BoardLayer*>(
            scene.layers[0].get()) != nullptr
    );

    BOOST_CHECK(
        dynamic_cast<PlayersLayer*>(
            scene.layers[1].get()) != nullptr
    );

    BOOST_CHECK(
        dynamic_cast<InfoLayer*>(
            scene.layers[2].get()) != nullptr
    );
}

BOOST_AUTO_TEST_CASE(TestSceneRestartGame)
{
    engine::Engine engine;
    Scene scene(engine);

    BOOST_REQUIRE_NO_THROW(scene.startGame());

    // Previous observers must be removed
    BOOST_REQUIRE_NO_THROW(scene.startGame());

    unregisterObservers(scene);

    BOOST_CHECK_EQUAL(scene.layers.size(), 4);
}

BOOST_AUTO_TEST_CASE(TestSceneDrawGame)
{
    engine::Engine engine;
    GameState& gameState = engine.getState();

    int stationId = 1;

    for (auto* player : gameState.getPlayers())
    {
        if (player)
            player->setCurrentStationId(stationId++);
    }

    Scene scene(engine);

    BOOST_REQUIRE_NO_THROW(scene.startGame());

    BOOST_CHECK_NO_THROW(scene.drawScene());

    unregisterObservers(scene);
}

BOOST_AUTO_TEST_CASE(TestSceneObserverNotification)
{
    engine::Engine engine;
    GameState& gameState = engine.getState();

    const auto players = gameState.getPlayers();

    BOOST_REQUIRE_GE(players.size(), 2);

    Scene scene(engine);

    BOOST_REQUIRE_NO_THROW(scene.startGame());

    BOOST_CHECK_NO_THROW(
        gameState.setCurrentPlayer(players[1])
    );

    unregisterObservers(scene);

    BOOST_CHECK(
        gameState.getCurrentPlayer() == players[1]
    );
}

BOOST_AUTO_TEST_CASE(TestSceneNormalMove)
{
    engine::Engine engine;
    placeAll(engine);
    GameState& game = engine.getState();
    Scene scene(engine);
    BOOST_REQUIRE_NO_THROW(scene.startGame());

    auto moves = engine::Rules::getLegalMoves(game, 0);
    BOOST_REQUIRE(!moves.empty());

    scene.onTicketChosen(moves[0].first, moves[0].second);

    BOOST_CHECK_EQUAL(game.getPlayers()[0]->getCurrentStationId(), moves[0].first);
    BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 1);
    BOOST_CHECK(scene.waitingNextPlayer);                    // écran de transition

    unregisterObservers(scene);
}

BOOST_AUTO_TEST_CASE(TestSceneIllegalMoveShowsMessage)
{
    engine::Engine engine;
    placeAll(engine);
    GameState& game = engine.getState();
    Scene scene(engine);
    BOOST_REQUIRE_NO_THROW(scene.startGame());

    const int start = game.getPlayers()[0]->getCurrentStationId();
    const std::vector<int> neighbors = game.getBoard().getNeighbors(start);
    int far = 1;                                             // une station non reliée
    while (far == start || std::find(neighbors.begin(), neighbors.end(), far) != neighbors.end())
        ++far;

    scene.onTicketChosen(far, TaxiTicket);

    BOOST_CHECK_EQUAL(game.getPlayers()[0]->getCurrentStationId(), start);   // rien n'a bougé
    BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 0);
    BOOST_CHECK(!scene.waitingNextPlayer);

    // L'encadré rouge du refus est dessiné (c'est à Mister X : il est sous la boîte du coup double)
    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));
    target.clear();
    dynamic_cast<InfoLayer*>(scene.layers[2].get())->draw(target);
    target.display();
    const unsigned int py = 860;
    BOOST_CHECK(target.getTexture().copyToImage().getPixel(25, py) == sf::Color(60, 20, 20));

    unregisterObservers(scene);
}

BOOST_AUTO_TEST_CASE(TestSceneCancelDoubleMove)
{
    engine::Engine engine;
    placeAll(engine);
    Scene scene(engine);
    BOOST_REQUIRE_NO_THROW(scene.startGame());

    scene.mode = MoveMode::DOUBLE_FIRST;
    scene.cancelDoubleMove();
    BOOST_CHECK(scene.mode == MoveMode::NORMAL);

    unregisterObservers(scene);
}

BOOST_AUTO_TEST_CASE(TestSceneDoubleMoveFirstMoveIllegalKeepsMode)
{
    engine::Engine engine;
    placeAll(engine);
    GameState& game = engine.getState();
    Scene scene(engine);
    BOOST_REQUIRE_NO_THROW(scene.startGame());

    scene.mode = MoveMode::DOUBLE_FIRST;
    scene.onTicketChosen(game.getPlayers()[1]->getCurrentStationId(), TaxiTicket);  // station d'un détective

    BOOST_CHECK(scene.mode == MoveMode::DOUBLE_FIRST);       // on reste à la 1re étape
    BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 0);    // rien n'a été joué

    unregisterObservers(scene);
}

BOOST_AUTO_TEST_CASE(TestSceneDoubleMove)
{
    engine::Engine engine;
    placeAll(engine);
    GameState& game = engine.getState();
    Scene scene(engine);
    BOOST_REQUIRE_NO_THROW(scene.startGame());

    auto* mrx = dynamic_cast<MrX*>(game.getPlayers()[0]);
    BOOST_REQUIRE(mrx != nullptr);
    const int start = mrx->getCurrentStationId();

    // Recherche d'un double coup légal : on simule la 1re étape, puis on annule
    bool found = false;
    int d1 = 0, d2 = 0;
    Ticket t1 = TaxiTicket, t2 = TaxiTicket;
    for (auto m1 : engine::Rules::getLegalMoves(game, 0))
    {
        mrx->setCurrentStationId(m1.first);
        auto seconds = engine::Rules::getLegalMoves(game, 0);
        mrx->setCurrentStationId(start);
        for (auto m2 : seconds)
        {
            if (engine::Rules::isLegalDoubleMove(game, 0, m1.first, m1.second, m2.first, m2.second))
            {
                d1 = m1.first; t1 = m1.second;
                d2 = m2.first; t2 = m2.second;
                found = true;
                break;
            }
        }
        if (found)
            break;
    }
    BOOST_REQUIRE(found);

    scene.mode = MoveMode::DOUBLE_FIRST;
    scene.onTicketChosen(d1, t1);
    BOOST_CHECK(scene.mode == MoveMode::DOUBLE_SECOND);

    scene.onTicketChosen(d2, t2);
    BOOST_CHECK(scene.mode == MoveMode::NORMAL);
    BOOST_CHECK_EQUAL(mrx->getCurrentStationId(), d2);
    BOOST_CHECK_EQUAL(mrx->getNbDoubleTicket(), 1);
    BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 1);
    BOOST_CHECK(scene.waitingNextPlayer);

    unregisterObservers(scene);
}

BOOST_AUTO_TEST_CASE(TestSceneBlockedDetectivePasses)
{
    engine::Engine engine;
    placeAll(engine);
    GameState& game = engine.getState();
    Scene scene(engine);
    BOOST_REQUIRE_NO_THROW(scene.startGame());

    game.getPlayers()[1]->setCurrentStationId(0);            // détective 1 : plus aucun coup

    auto moves = engine::Rules::getLegalMoves(game, 0);
    BOOST_REQUIRE(!moves.empty());
    scene.onTicketChosen(moves[0].first, moves[0].second);

    BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 2);    // le détective 1 a passé
    BOOST_CHECK(scene.statusMessage.find("cannot move") != std::string::npos);

    unregisterObservers(scene);
}

BOOST_AUTO_TEST_CASE(TestSceneNextPlayerScreen)
{
    engine::Engine engine;
    placeAll(engine);
    GameState& game = engine.getState();
    Scene scene(engine);
    BOOST_REQUIRE_NO_THROW(scene.startGame());

    auto moves = engine::Rules::getLegalMoves(game, 0);
    BOOST_REQUIRE(!moves.empty());
    scene.onTicketChosen(moves[0].first, moves[0].second);
    BOOST_REQUIRE(scene.waitingNextPlayer);
    BOOST_CHECK_NO_THROW(scene.drawScene());                 // écran de transition

    BOOST_CHECK(scene.waitingNextPlayer);

    // Fin de partie : Mister X a tenu jusqu'au bout
    game.setTurn(25);
    BOOST_CHECK_NO_THROW(scene.drawScene());

    // Fin de partie : un détective a capturé Mister X
    game.setTurn(5);
    game.getPlayers()[1]->setCurrentStationId(game.getPlayers()[0]->getCurrentStationId());
    BOOST_CHECK_NO_THROW(scene.drawScene());

    unregisterObservers(scene);
}

