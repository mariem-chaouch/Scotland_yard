#include <boost/test/unit_test.hpp>
#include <SFML/Graphics.hpp>

#include "../../src/client/render/Scene.h"
#include "../../src/client/render/BoardLayer.h"
#include "../../src/client/render/PlayersLayer.h"
#include "../../src/client/render/InfoLayer.h"
#include "../../src/client/render/MainMenuLayer.h"

#include "../../src/shared/state/GameState.h"
#include "../../src/shared/engine/Engine.h"
#include "../../src/shared/state/Observer.h"
#include "../../src/shared/state/MrX.h"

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

// Simulate a mouse click using world coordinates
static void simulateClick(
    Scene& scene,
    sf::Vector2f position,
    sf::Mouse::Button button = sf::Mouse::Left)
{
    const auto pixel =
        scene.window.mapCoordsToPixel(position);

    sf::Event event{};

    event.type = sf::Event::MouseButtonPressed;
    event.mouseButton.button = button;
    event.mouseButton.x = pixel.x;
    event.mouseButton.y = pixel.y;

    scene.handleEvent(event);
}

// Simulate a keyboard event
static void simulateKey(
    Scene& scene,
    sf::Keyboard::Key key)
{
    sf::Event event{};

    event.type = sf::Event::KeyPressed;
    event.key.code = key;

    scene.handleEvent(event);
}

// ========================================
// SCENE CONSTRUCTION AND INITIALIZATION
// ========================================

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

// ========================================
// GAME INITIALIZATION
// ========================================

BOOST_AUTO_TEST_CASE(TestSceneStartGame)
{
    engine::Engine engine;
    Scene scene(engine);

    BOOST_REQUIRE_NO_THROW(scene.startGame());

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

BOOST_AUTO_TEST_CASE(TestSceneDrawMultipleFrames)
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

    for (int i = 0; i < 3; ++i)
    {
        BOOST_CHECK_NO_THROW(scene.drawScene());
    }

    unregisterObservers(scene);
}

// ========================================
// OBSERVER PATTERN
// ========================================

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

BOOST_AUTO_TEST_CASE(TestSceneRepeatedObserverNotification)
{
    engine::Engine engine;
    GameState& gameState = engine.getState();

    const auto players = gameState.getPlayers();

    BOOST_REQUIRE_GE(players.size(), 2);

    Scene scene(engine);

    BOOST_REQUIRE_NO_THROW(scene.startGame());

    for (auto* player : players)
    {
        if (!player)
            continue;

        BOOST_CHECK_NO_THROW(
            gameState.setCurrentPlayer(player)
        );

        BOOST_CHECK(
            gameState.getCurrentPlayer() == player
        );
    }

    unregisterObservers(scene);
}

// ========================================
// WINDOW EVENTS
// ========================================

BOOST_AUTO_TEST_CASE(TestSceneCloseEvent)
{
    engine::Engine engine;
    Scene scene(engine);

    BOOST_REQUIRE(scene.window.isOpen());

    sf::Event event{};

    event.type = sf::Event::Closed;

    scene.handleEvent(event);

    BOOST_CHECK(!scene.window.isOpen());
}

BOOST_AUTO_TEST_CASE(TestSceneResizeEvent)
{
    engine::Engine engine;
    Scene scene(engine);

    sf::Event event{};

    event.type = sf::Event::Resized;
    event.size.width = 800;
    event.size.height = 600;

    BOOST_CHECK_NO_THROW(scene.handleEvent(event));

    const auto size =
        scene.window.getView().getSize();

    BOOST_CHECK_EQUAL(size.x, 800.f);
    BOOST_CHECK_EQUAL(size.y, 600.f);
}

BOOST_AUTO_TEST_CASE(TestSceneMultipleResizeEvents)
{
    engine::Engine engine;
    Scene scene(engine);

    sf::Event event{};

    event.type = sf::Event::Resized;

    event.size.width = 800;
    event.size.height = 600;

    scene.handleEvent(event);

    BOOST_CHECK_EQUAL(
        scene.window.getView().getSize().x,
        800.f
    );

    BOOST_CHECK_EQUAL(
        scene.window.getView().getSize().y,
        600.f
    );

    event.size.width = 1280;
    event.size.height = 720;

    scene.handleEvent(event);

    BOOST_CHECK_EQUAL(
        scene.window.getView().getSize().x,
        1280.f
    );

    BOOST_CHECK_EQUAL(
        scene.window.getView().getSize().y,
        720.f
    );
}

// ========================================
// KEYBOARD EVENTS
// ========================================

BOOST_AUTO_TEST_CASE(TestSceneIgnoredKeyboardEvent)
{
    engine::Engine engine;
    Scene scene(engine);

    BOOST_CHECK_NO_THROW(
        simulateKey(scene, sf::Keyboard::A)
    );

    BOOST_CHECK(scene.window.isOpen());

    BOOST_CHECK_EQUAL(scene.layers.size(), 1);
}

BOOST_AUTO_TEST_CASE(TestSceneEnterWithoutTransition)
{
    engine::Engine engine;
    Scene scene(engine);

    BOOST_CHECK_NO_THROW(
        simulateKey(scene, sf::Keyboard::Enter)
    );

    BOOST_CHECK(scene.window.isOpen());

    BOOST_CHECK_EQUAL(scene.layers.size(), 1);
}

BOOST_AUTO_TEST_CASE(TestSceneEscapeKey)
{
    engine::Engine engine;
    Scene scene(engine);

    BOOST_CHECK_NO_THROW(
        simulateKey(scene, sf::Keyboard::Escape)
    );

    BOOST_CHECK(scene.window.isOpen());
}

// ========================================
// MOUSE EVENTS
// ========================================

BOOST_AUTO_TEST_CASE(TestSceneRightClickIgnored)
{
    engine::Engine engine;
    Scene scene(engine);

    BOOST_CHECK_NO_THROW(
        simulateClick(
            scene,
            {100.f, 100.f},
            sf::Mouse::Right
        )
    );

    BOOST_CHECK_EQUAL(scene.layers.size(), 1);
}

BOOST_AUTO_TEST_CASE(TestSceneMiddleClickIgnored)
{
    engine::Engine engine;
    Scene scene(engine);

    BOOST_CHECK_NO_THROW(
        simulateClick(
            scene,
            {100.f, 100.f},
            sf::Mouse::Middle
        )
    );

    BOOST_CHECK_EQUAL(scene.layers.size(), 1);
}

BOOST_AUTO_TEST_CASE(TestSceneMouseMovedEvent)
{
    engine::Engine engine;
    Scene scene(engine);

    sf::Event event{};

    event.type = sf::Event::MouseMoved;
    event.mouseMove.x = 100;
    event.mouseMove.y = 100;

    BOOST_CHECK_NO_THROW(scene.handleEvent(event));

    BOOST_CHECK_EQUAL(scene.layers.size(), 1);
}

// ========================================
// MAIN MENU EVENTS
// ========================================

BOOST_AUTO_TEST_CASE(TestSceneClickOutsideStartButton)
{
    engine::Engine engine;
    Scene scene(engine);

    scene.initScene();

    BOOST_REQUIRE_EQUAL(scene.layers.size(), 1);

    auto* menu = dynamic_cast<MainMenuLayer*>(
        scene.layers[0].get()
    );

    BOOST_REQUIRE(menu != nullptr);

    const auto size = scene.window.getSize();

    sf::Vector2f outsidePosition;
    bool found = false;

    for (unsigned int y = 0;
         y < size.y && !found;
         y += 10)
    {
        for (unsigned int x = 0;
             x < size.x;
             x += 10)
        {
            const auto position =
                scene.window.mapPixelToCoords(
                    sf::Vector2i(x, y)
                );

            if (!menu->isStartButtonClicked(position))
            {
                outsidePosition = position;
                found = true;
                break;
            }
        }
    }

    BOOST_REQUIRE_MESSAGE(
        found,
        "No position outside the Start button was found"
    );

    BOOST_CHECK_NO_THROW(
        simulateClick(scene, outsidePosition)
    );

    unregisterObservers(scene);

    BOOST_CHECK_EQUAL(scene.layers.size(), 1);
}

// ========================================
// BOARD EVENTS
// ========================================

BOOST_AUTO_TEST_CASE(TestSceneClickOutsideBoard)
{
    engine::Engine engine;
    Scene scene(engine);

    BOOST_REQUIRE_NO_THROW(scene.startGame());

    BOOST_CHECK_NO_THROW(
        simulateClick(scene, {0.f, 0.f})
    );

    unregisterObservers(scene);

    BOOST_CHECK_EQUAL(scene.layers.size(), 3);
}

BOOST_AUTO_TEST_CASE(TestSceneClickOnStation)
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

    auto* board =
        dynamic_cast<BoardLayer*>(
            scene.layers[0].get()
        );

    BOOST_REQUIRE(board != nullptr);

    // Draw the board to initialize its bounds
    scene.drawScene();

    const auto bounds = board->getMapBounds();

    const auto position =
        gameState.getBoard()
            .getStation(100)
            .getPosition();

    const sf::Vector2f stationPosition(
        bounds.left + position.x * bounds.width,
        bounds.top + position.y * bounds.height
    );

    BOOST_CHECK_NO_THROW(
        simulateClick(scene, stationPosition)
    );

    unregisterObservers(scene);

    BOOST_CHECK_EQUAL(
        board->getSelectedStationId(),
        100
    );
}

// ========================================
// DOUBLE MOVE EVENTS
// ========================================

BOOST_AUTO_TEST_CASE(TestSceneDoubleMoveButton)
{
    engine::Engine engine;
    GameState& gameState = engine.getState();

    Scene scene(engine);

    const auto players = gameState.getPlayers();

    BOOST_REQUIRE(!players.empty());

    auto* mrx = dynamic_cast<MrX*>(players[0]);

    BOOST_REQUIRE(mrx != nullptr);
    BOOST_REQUIRE(mrx->hasDoubleTicket());

    gameState.setCurrentPlayer(mrx);

    BOOST_REQUIRE_NO_THROW(scene.startGame());

    auto* info =
        dynamic_cast<InfoLayer*>(
            scene.layers[2].get()
        );

    BOOST_REQUIRE(info != nullptr);

    const auto rect =
        info->getDoubleMoveButtonRect();

    const sf::Vector2f center(
        rect.left + rect.width / 2.f,
        rect.top + rect.height / 2.f
    );

    BOOST_CHECK(
        info->isDoubleMoveButtonClicked(center)
    );

    // Activate double move
    BOOST_CHECK_NO_THROW(
        simulateClick(scene, center)
    );

    // Cancel double move
    BOOST_CHECK_NO_THROW(
        simulateClick(scene, center)
    );

    unregisterObservers(scene);

    BOOST_CHECK_EQUAL(scene.layers.size(), 3);
}

BOOST_AUTO_TEST_CASE(TestSceneDoubleMoveButtonDetective)
{
    engine::Engine engine;
    GameState& gameState = engine.getState();

    const auto players = gameState.getPlayers();

    BOOST_REQUIRE_GE(players.size(), 2);

    gameState.setCurrentPlayer(players[1]);

    Scene scene(engine);

    BOOST_REQUIRE_NO_THROW(scene.startGame());

    auto* info =
        dynamic_cast<InfoLayer*>(
            scene.layers[2].get()
        );

    BOOST_REQUIRE(info != nullptr);

    const auto rect =
        info->getDoubleMoveButtonRect();

    const sf::Vector2f center(
        rect.left + rect.width / 2.f,
        rect.top + rect.height / 2.f
    );

    BOOST_CHECK(
        !info->isDoubleMoveButtonClicked(center)
    );

    BOOST_CHECK_NO_THROW(
        simulateClick(scene, center)
    );

    unregisterObservers(scene);

    BOOST_CHECK_EQUAL(scene.layers.size(), 3);
}