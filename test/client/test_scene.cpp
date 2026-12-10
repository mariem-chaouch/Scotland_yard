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
    BOOST_CHECK_EQUAL(scene.nextPlayerName(), "Blue detective");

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
    scene.infoLayer->draw(target);
    target.display();
    const unsigned int py = static_cast<unsigned int>(210 + game.getPlayers().size() * 110 + 100 + 60);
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

    const sf::Vector2u size = scene.window.getSize();
    BOOST_CHECK(scene.isNextButtonClicked({size.x / 2.f, size.y / 2.f + 80.f}));
    BOOST_CHECK(!scene.isNextButtonClicked({0.f, 0.f}));

    // Fin de partie : Mister X a tenu jusqu'au bout
    game.setTurn(25);
    BOOST_CHECK_NO_THROW(scene.drawScene());

    // Fin de partie : un détective a capturé Mister X
    game.setTurn(5);
    game.getPlayers()[1]->setCurrentStationId(game.getPlayers()[0]->getCurrentStationId());
    BOOST_CHECK_NO_THROW(scene.drawScene());

    unregisterObservers(scene);
}

// ---------- Helpers ----------

namespace render { std::string describe(engine::MoveError error); }

static sf::Event makeClick(int x, int y, sf::Mouse::Button b = sf::Mouse::Left)
{
    sf::Event e;
    e.type = sf::Event::MouseButtonPressed;
    e.mouseButton.button = b;
    e.mouseButton.x = x;
    e.mouseButton.y = y;
    return e;
}

static sf::Event makeKey(sf::Keyboard::Key k)
{
    sf::Event e;
    e.type = sf::Event::KeyPressed;
    e.key.code = k;
    e.key.alt = e.key.control = e.key.shift = e.key.system = false;
    return e;
}

static sf::Vector2f stationScreenPos(Scene& scene, BoardLayer& board, int id)
{
    const auto p = scene.gameState.getBoard().getStation(id).getPosition();
    const sf::FloatRect b = board.getMapBounds();
    return { b.left + p.x * b.width, b.top + p.y * b.height };
}

// Mister X joue un coup légal -> écran de transition
static void mrxPlaysLegalMove(Scene& scene, engine::Engine& engine)
{
    auto moves = engine::Rules::getLegalMoves(scene.gameState, 0);
    BOOST_REQUIRE(!moves.empty());
    scene.onTicketChosen(moves[0].first, moves[0].second);
    BOOST_REQUIRE(scene.waitingNextPlayer);
    BOOST_REQUIRE_EQUAL(engine.getCurrentPlayerIndex(), 1);
}

// ---------- describe() : toutes les erreurs ----------

BOOST_AUTO_TEST_CASE(TestDescribeAllMoveErrors)
{
    using namespace engine;
    BOOST_CHECK_EQUAL(describe(GAME_NOT_STARTED),    "The game has not started");
    BOOST_CHECK_EQUAL(describe(UNKNOWN_PLAYER),      "Unknown player");
    BOOST_CHECK_EQUAL(describe(NOT_CONNECTED),       "These stations are not connected");
    BOOST_CHECK_EQUAL(describe(WRONG_TICKET),        "No link between them with this ticket");
    BOOST_CHECK_EQUAL(describe(NO_TICKET_LEFT),      "No ticket left for this transport");
    BOOST_CHECK_EQUAL(describe(STATION_OCCUPIED),    "Station occupied by a detective");
    BOOST_CHECK_EQUAL(describe(NO_DOUBLE_TICKET),    "No double ticket left");
    BOOST_CHECK_EQUAL(describe(DOUBLE_ON_LAST_TURN), "No double move on the last turn");
    BOOST_CHECK_EQUAL(describe(NOT_ENOUGH_BLACK),    "Two black moves need 2 black tickets");
    BOOST_CHECK_EQUAL(describe(NOT_MRX),             "Only Mister X can double move");
    BOOST_CHECK_EQUAL(describe(MOVE_ALLOWED),        "");   // branche default
}

// ---------- handleEvent ----------

BOOST_AUTO_TEST_CASE(TestSceneHandleEventClosed)
{
    engine::Engine engine;
    Scene scene(engine);

    sf::Event e;
    e.type = sf::Event::Closed;
    scene.handleEvent(e);

    BOOST_CHECK(!scene.window.isOpen());
}

BOOST_AUTO_TEST_CASE(TestSceneHandleEventResized)
{
    engine::Engine engine;
    Scene scene(engine);

    sf::Event e;
    e.type = sf::Event::Resized;
    e.size.width = 800;
    e.size.height = 600;
    scene.handleEvent(e);

    BOOST_CHECK_EQUAL(scene.window.getView().getSize().x, 800.f);
    BOOST_CHECK_EQUAL(scene.window.getView().getSize().y, 600.f);
}

BOOST_AUTO_TEST_CASE(TestSceneHandleEventIgnoresOtherEvents)
{
    engine::Engine engine;
    Scene scene(engine);

    scene.handleEvent(makeClick(1210, 710, sf::Mouse::Right));   // clic droit
    sf::Event e;
    e.type = sf::Event::LostFocus;
    scene.handleEvent(e);
    scene.handleEvent(makeKey(sf::Keyboard::Enter));             // pas d'écran de transition

    BOOST_CHECK_EQUAL(scene.layers.size(), 1);
}

// ---------- Menu ----------

BOOST_AUTO_TEST_CASE(TestSceneMenuClickOutsideButtonDoesNothing)
{
    engine::Engine engine;
    Scene scene(engine);
    scene.initScene();
    scene.drawScene();

    scene.handleEvent(makeClick(5, 5));

    BOOST_CHECK_EQUAL(scene.layers.size(), 1);
    BOOST_CHECK(dynamic_cast<MainMenuLayer*>(scene.layers[0].get()) != nullptr);
}

BOOST_AUTO_TEST_CASE(TestSceneMenuClickOnStartButtonStartsGame)
{
    engine::Engine engine;
    Scene scene(engine);
    scene.initScene();
    scene.drawScene();

    scene.handleClick({1210.f, 710.f});   // dans le bouton (1200,700, échelle 0.2)

    BOOST_REQUIRE_EQUAL(scene.layers.size(), 3);
    BOOST_CHECK(dynamic_cast<BoardLayer*>(scene.layers[0].get()) != nullptr);

    unregisterObservers(scene);
}

// ---------- Écran de transition ----------

BOOST_AUTO_TEST_CASE(TestSceneEnterKeyAdvancesToNextPlayer)
{
    engine::Engine engine;
    placeAll(engine);
    Scene scene(engine);
    BOOST_REQUIRE_NO_THROW(scene.startGame());
    mrxPlaysLegalMove(scene, engine);

    scene.handleEvent(makeKey(sf::Keyboard::A));        // autre touche : ignorée
    BOOST_CHECK(scene.waitingNextPlayer);

    scene.handleEvent(makeKey(sf::Keyboard::Enter));
    BOOST_CHECK(!scene.waitingNextPlayer);

    unregisterObservers(scene);
}

BOOST_AUTO_TEST_CASE(TestSceneNextButtonClick)
{
    engine::Engine engine;
    placeAll(engine);
    Scene scene(engine);
    BOOST_REQUIRE_NO_THROW(scene.startGame());
    mrxPlaysLegalMove(scene, engine);

    scene.handleClick({1.f, 1.f});                      // hors du bouton
    BOOST_CHECK(scene.waitingNextPlayer);

    const sf::Vector2u size = scene.window.getSize();
    scene.handleEvent(makeClick((int)(size.x / 2.f), (int)(size.y / 2.f + 80.f)));
    BOOST_CHECK(!scene.waitingNextPlayer);

    unregisterObservers(scene);
}

// ---------- Fin de partie -> retour au menu ----------

BOOST_AUTO_TEST_CASE(TestSceneGameOverEnterGoesBackToMenu)
{
    engine::Engine engine;
    placeAll(engine);
    GameState& game = engine.getState();
    Scene scene(engine);
    BOOST_REQUIRE_NO_THROW(scene.startGame());

    game.setTurn(25);                                   // Mister X a tenu : partie finie
    BOOST_REQUIRE(engine::Rules::isGameOver(game));
    scene.waitingNextPlayer = true;

    scene.handleEvent(makeKey(sf::Keyboard::Enter));

    BOOST_REQUIRE_EQUAL(scene.layers.size(), 1);
    BOOST_CHECK(dynamic_cast<MainMenuLayer*>(scene.layers[0].get()) != nullptr);
    BOOST_CHECK(!scene.waitingNextPlayer);
    BOOST_CHECK(scene.infoLayer == nullptr);
}

BOOST_AUTO_TEST_CASE(TestSceneGameOverButtonGoesBackToMenu)
{
    engine::Engine engine;
    placeAll(engine);
    GameState& game = engine.getState();
    Scene scene(engine);
    BOOST_REQUIRE_NO_THROW(scene.startGame());

    game.setTurn(25);
    scene.waitingNextPlayer = true;

    const sf::Vector2u size = scene.window.getSize();
    scene.handleClick({size.x / 2.f, size.y / 2.f + 80.f});

    BOOST_REQUIRE_EQUAL(scene.layers.size(), 1);
    BOOST_CHECK(dynamic_cast<MainMenuLayer*>(scene.layers[0].get()) != nullptr);
}

BOOST_AUTO_TEST_CASE(TestSceneGameOverMrXBlockedScreen)
{
    engine::Engine engine;
    placeAll(engine);
    GameState& game = engine.getState();
    Scene scene(engine);
    BOOST_REQUIRE_NO_THROW(scene.startGame());

    // Mister X n'a plus de coup légal : un détective sur chacune de ses stations voisines
    const int mrxStation = game.getPlayers()[0]->getCurrentStationId();
    const auto neighbors = game.getBoard().getNeighbors(mrxStation);
    auto players = game.getPlayers();

    // On ne peut pas bloquer avec 4 détectives si Mister X a plus de 4 voisins
    BOOST_REQUIRE_LE(neighbors.size(), players.size() - 1);

    for (std::size_t i = 0; i < neighbors.size(); ++i)
        players[i + 1]->setCurrentStationId(neighbors[i]);

    BOOST_REQUIRE(engine::Rules::getLegalMoves(game, 0).empty());
    scene.waitingNextPlayer = true;

    BOOST_CHECK_NO_THROW(scene.drawScene());

    unregisterObservers(scene);
}

// ---------- Bouton double move ----------

BOOST_AUTO_TEST_CASE(TestSceneDoubleMoveButtonToggle)
{
    engine::Engine engine;
    placeAll(engine);
    Scene scene(engine);
    BOOST_REQUIRE_NO_THROW(scene.startGame());
    scene.drawScene();

    const sf::FloatRect r = scene.infoLayer->getDoubleMoveButtonRect();
    const sf::Vector2f btn(r.left + r.width / 2.f, r.top + r.height / 2.f);
    BOOST_REQUIRE(scene.infoLayer->isDoubleMoveButtonClicked(btn));

    scene.handleClick(btn);                              // NORMAL -> DOUBLE_FIRST
    BOOST_CHECK(scene.mode == MoveMode::DOUBLE_FIRST);

    scene.handleClick(btn);                              // -> cancelDoubleMove
    BOOST_CHECK(scene.mode == MoveMode::NORMAL);

    unregisterObservers(scene);
}

// ---------- Plateau et roue de transport ----------

BOOST_AUTO_TEST_CASE(TestSceneBoardClickSelectsStation)
{
    engine::Engine engine;
    placeAll(engine);
    GameState& game = engine.getState();
    Scene scene(engine);
    BOOST_REQUIRE_NO_THROW(scene.startGame());
    scene.drawScene();

    auto* board = dynamic_cast<BoardLayer*>(scene.layers[0].get());
    BOOST_REQUIRE(board != nullptr);

    const int id = game.getPlayers()[0]->getCurrentStationId();
    const sf::Vector2f pos = stationScreenPos(scene, *board, id);

    scene.handleEvent(makeClick((int) pos.x, (int) pos.y));   // couvre aussi mapPixelToCoords
    BOOST_CHECK_EQUAL(board->getSelectedStationId(), id);

    scene.handleClick({1.f, 1.f});                            // clic dans le vide
    BOOST_CHECK_EQUAL(board->getSelectedStationId(), -1);

    unregisterObservers(scene);
}

// Roue à 4 parts (tour de Mister X) : taxi, métro, bus, noir
BOOST_AUTO_TEST_CASE(TestSceneWheelWithBlackTicket)
{
    engine::Engine engine;
    placeAll(engine);
    GameState& game = engine.getState();
    Scene scene(engine);
    BOOST_REQUIRE_NO_THROW(scene.startGame());
    scene.drawScene();

    auto* board = dynamic_cast<BoardLayer*>(scene.layers[0].get());
    BOOST_REQUIRE(board != nullptr);

    auto* mrx = dynamic_cast<MrX*>(game.getPlayers()[0]);
    BOOST_REQUIRE(mrx != nullptr);
    BOOST_REQUIRE(mrx->getNbOfTickets(BlackTicket) > 0);

    const sf::Vector2f pos = stationScreenPos(scene, *board, mrx->getCurrentStationId());

    // Angles (0° = haut) : taxi 0-90, métro 90-180, bus 180-270, noir 270-360
    const sf::Vector2f offsets[4] = { {20, -20}, {20, 20}, {-20, 20}, {-20, -20} };

    for (const auto& off : offsets)
    {
        BOOST_REQUIRE(board->selectStationAt(pos));
        scene.mode = MoveMode::DOUBLE_FIRST;     // aucun coup réel, mais onTicketChosen est appelé
        scene.handleClick({pos.x + off.x, pos.y + off.y});
        scene.cancelDoubleMove();
    }

    unregisterObservers(scene);
}

// Roue à 3 parts (tour d'un détective)
BOOST_AUTO_TEST_CASE(TestSceneWheelWithoutBlackTicket)
{
    engine::Engine engine;
    placeAll(engine);
    GameState& game = engine.getState();
    Scene scene(engine);
    BOOST_REQUIRE_NO_THROW(scene.startGame());
    scene.drawScene();

    auto* board = dynamic_cast<BoardLayer*>(scene.layers[0].get());
    BOOST_REQUIRE(board != nullptr);

    mrxPlaysLegalMove(scene, engine);
    scene.handleEvent(makeKey(sf::Keyboard::Enter));
    BOOST_REQUIRE(!scene.waitingNextPlayer);

    scene.drawScene();
    const sf::Vector2f pos = stationScreenPos(scene, *board,
                                              game.getPlayers()[1]->getCurrentStationId());

    // Secteurs de 120° : taxi 0-120, métro 120-240, bus 240-360
    const sf::Vector2f offsets[3] = { {20, -20}, {20, 20}, {-20, -20} };

    for (const auto& off : offsets)
    {
        BOOST_REQUIRE(board->selectStationAt(pos));
        scene.mode = MoveMode::DOUBLE_FIRST;
        scene.handleClick({pos.x + off.x, pos.y + off.y});
        scene.cancelDoubleMove();
    }

    unregisterObservers(scene);
}

// ---------- Coup double : 2e étape illégale ----------

BOOST_AUTO_TEST_CASE(TestSceneDoubleMoveSecondMoveIllegalKeepsMode)
{
    engine::Engine engine;
    placeAll(engine);
    GameState& game = engine.getState();
    Scene scene(engine);
    BOOST_REQUIRE_NO_THROW(scene.startGame());

    auto moves = engine::Rules::getLegalMoves(game, 0);
    BOOST_REQUIRE(!moves.empty());

    scene.mode = MoveMode::DOUBLE_FIRST;
    scene.onTicketChosen(moves[0].first, moves[0].second);
    BOOST_REQUIRE(scene.mode == MoveMode::DOUBLE_SECOND);

    // 2e étape illégale : la station d'un détective
    scene.onTicketChosen(game.getPlayers()[1]->getCurrentStationId(), TaxiTicket);

    BOOST_CHECK(scene.mode == MoveMode::DOUBLE_SECOND);
    BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 0);

    unregisterObservers(scene);
}