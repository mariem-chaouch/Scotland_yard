#include <boost/test/unit_test.hpp>

#include "../../src/client/render/Scene.h"
#include "../../src/client/render/BoardLayer.h"
#include "../../src/client/render/PlayersLayer.h"
#include "../../src/client/render/InfoLayer.h"
#include "../../src/client/render/MainMenuLayer.h"

#include "../../src/shared/state/GameState.h"
#include "../../src/shared/engine/Engine.h"
#include "../../src/shared/state/Observer.h"

using namespace render;
using namespace state;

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
    GameState& gameState = engine.getState();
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
    GameState& gameState = engine.getState();
    Scene scene(engine);

    BOOST_CHECK_NO_THROW(scene.initScene());
}

BOOST_AUTO_TEST_CASE(TestSceneDrawFrame)
{
    engine::Engine engine;
    GameState& gameState = engine.getState();
    Scene scene(engine);

    BOOST_REQUIRE_NO_THROW(scene.initScene());

    BOOST_CHECK_NO_THROW(scene.drawScene());
}

BOOST_AUTO_TEST_CASE(TestSceneRunReturnsWhenWindowIsClosed)
{
    engine::Engine engine;
    GameState& gameState = engine.getState();
    Scene scene(engine);

    scene.window.close();

    BOOST_CHECK_NO_THROW(scene.runScene());

    BOOST_CHECK(!scene.window.isOpen());
}

BOOST_AUTO_TEST_CASE(TestSceneStartGame)
{
    engine::Engine engine;
    GameState& gameState = engine.getState();
    Scene scene(engine);

    BOOST_REQUIRE_NO_THROW(scene.startGame());

    BOOST_CHECK_EQUAL(gameState.getTurn(), 1);
    BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 0);
    for (auto* player : gameState.getPlayers())
        BOOST_CHECK_NE(player->getCurrentStationId(), 0);

    unregisterObservers(scene);

    BOOST_REQUIRE_EQUAL(scene.layers.size(), 3);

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
    GameState& gameState = engine.getState();
    Scene scene(engine);

    BOOST_REQUIRE_NO_THROW(scene.startGame());

    // Previous observers must be removed
    BOOST_REQUIRE_NO_THROW(scene.startGame());

    unregisterObservers(scene);

    BOOST_CHECK_EQUAL(scene.layers.size(), 3);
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
