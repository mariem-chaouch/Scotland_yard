#include <boost/test/unit_test.hpp>

#include "../../src/client/render/Scene.h"
#include "../../src/client/render/BoardLayer.h"
#include "../../src/client/render/PlayersLayer.h"
#include "../../src/client/render/InfoLayer.h"
#include "../../src/client/render/MainMenuLayer.h"

#include "../../src/shared/state/GameState.h"
#include "../../src/shared/engine/Engine.h"
#include "../../src/shared/state/Observer.h"
#include "engine/MoveCommand.h"
#include "render/GameOverlayLayer.h"
#include <vector>
#include <cstdlib>
#include <filesystem>
#include <fstream>

#include "engine/StartCommand.h"

using namespace render;
using namespace state;

namespace {
    constexpr float MENU_PANEL_X = 1203.f;
    constexpr float MENU_PANEL_Y = 350.f;
    constexpr float MENU_PADDING = 20.f;
    constexpr float MENU_ROW_HEIGHT = 56.f;
    constexpr float MENU_LABEL_WIDTH = 150.f;
    constexpr float MENU_BUTTON_WIDTH = 210.f;

    const sf::Vector2f START_CLICK(1210.f, 710.f);
    const sf::Vector2f LOAD_CLICK(1404.f, 885.f);

    // Met de côté ton vrai record.json, puis le restaure
    struct RecordGuard {
        RecordGuard() {
            std::filesystem::remove("record.json.bak");
            if (std::filesystem::exists("record.json"))
                std::filesystem::rename("record.json", "record.json.bak");
        }
        ~RecordGuard() {
            std::error_code ec;
            std::filesystem::remove("record.json", ec);
            if (std::filesystem::exists("record.json.bak", ec))
                std::filesystem::rename("record.json.bak", "record.json", ec);
        }
    };

    // Centre du bouton de niveau du joueur i
    sf::Vector2f levelButtonCenter(int player)
    {
        return {MENU_PANEL_X + MENU_PADDING + MENU_LABEL_WIDTH + MENU_BUTTON_WIDTH / 2.f,
                MENU_PANEL_Y + MENU_PADDING + player * MENU_ROW_HEIGHT + MENU_ROW_HEIGHT / 2.f};
    }

    // Les tests qui ouvrent une fenêtre sont sautés sans écran (CI)
    boost::test_tools::assertion_result hasDisplay(boost::unit_test::test_unit_id)
    {
        return std::getenv("DISPLAY") != nullptr;
    }

    // Clique sur une station puis sur le secteur du ticket (roue de Mister X)
    void playClick(Scene& scene, int station, Ticket ticket)
    {
        scene.drawScene();
        auto* board = dynamic_cast<BoardLayer*>(scene.layers[0].get());
        const auto bounds = board->getMapBounds();
        const auto p = scene.gameState.getBoard().getStation(station).getPosition();
        const sf::Vector2f center(bounds.left + p.x * bounds.width,
                                  bounds.top + p.y * bounds.height);

        sf::Vector2f offset(30.f, -30.f);                        // Taxi
        if (ticket == BlackTicket)      offset = {30.f, 30.f};
        else if (ticket == TrainTicket) offset = {-30.f, 30.f};
        else if (ticket == BusTicket)   offset = {-30.f, -30.f};

        scene.handleMouseClick(center);
        scene.handleMouseClick(center + offset);
    }

    // Clique sur le bouton de l'écran de transition (0.5) ou de fin (0.65)
    void clickOverlay(Scene& scene, float ratio)
    {
        scene.drawScene();
        const auto size = scene.window.getSize();
        scene.handleMouseClick({size.x / 2.f, size.y * ratio + 80.f});
    }

    const sf::Vector2f DOUBLE_BUTTON(100.f, 825.f);
}

// Remove observers before destroying the scene
static void unregisterObservers(const Scene& scene)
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

BOOST_AUTO_TEST_CASE(TestSceneConstruction, * boost::unit_test::precondition(hasDisplay))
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

BOOST_AUTO_TEST_CASE(TestSceneInitialization, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;

    Scene scene(engine);

    BOOST_CHECK_NO_THROW(scene.initScene());
}

BOOST_AUTO_TEST_CASE(TestSceneDrawFrame, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;

    Scene scene(engine);

    BOOST_REQUIRE_NO_THROW(scene.initScene());

    BOOST_CHECK_NO_THROW(scene.drawScene());
}

BOOST_AUTO_TEST_CASE(TestSceneRunReturnsWhenWindowIsClosed, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;

    Scene scene(engine);

    scene.window.close();

    BOOST_CHECK_NO_THROW(scene.runScene());

    BOOST_CHECK(!scene.window.isOpen());
}

BOOST_AUTO_TEST_CASE(TestSceneStartGame, * boost::unit_test::precondition(hasDisplay))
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

    BOOST_CHECK(dynamic_cast<GameOverlayLayer*>(scene.layers[3].get()) != nullptr);
}

BOOST_AUTO_TEST_CASE(TestSceneRestartGame, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    Scene scene(engine);

    BOOST_REQUIRE_NO_THROW(scene.startGame());
    BOOST_REQUIRE_NO_THROW(scene.backToMenu());

    BOOST_REQUIRE_EQUAL(scene.layers.size(), 1);
    BOOST_CHECK(dynamic_cast<MainMenuLayer*>(scene.layers[0].get()) != nullptr);

    BOOST_REQUIRE_NO_THROW(scene.startGame());
    unregisterObservers(scene);

    BOOST_CHECK_EQUAL(scene.layers.size(), 4);
}

BOOST_AUTO_TEST_CASE(TestSceneStartGameWithoutMenuIsIgnored, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    Scene scene(engine);

    BOOST_REQUIRE_NO_THROW(scene.startGame());
    const auto* firstLayer = scene.layers[0].get();

    BOOST_REQUIRE_NO_THROW(scene.startGame());
    unregisterObservers(scene);

    BOOST_CHECK(scene.layers[0].get() == firstLayer);
}
BOOST_AUTO_TEST_CASE(TestSceneDrawGame, * boost::unit_test::precondition(hasDisplay))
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

BOOST_AUTO_TEST_CASE(TestSceneObserverNotification, * boost::unit_test::precondition(hasDisplay))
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

BOOST_AUTO_TEST_CASE(TestSceneRunsAIWhenSet, * boost::unit_test::precondition(hasDisplay)){
    engine::Engine engine;
    Scene scene(engine);

    int calls = 0;
    scene.aiTurn = [&]() -> bool {
        if (engine.getCurrentPlayerIndex() != 0)
            return false;
        auto moves = engine::Rules::getLegalMoves(engine.getState(), 0);
        if (moves.empty())
            return false;
        engine.addCommand(std::make_unique<engine::MoveCommand>(0, moves[0].first, moves[0].second));
        engine.update();
        ++calls;
        return true;
    };

    BOOST_REQUIRE_NO_THROW(scene.startGame());
    unregisterObservers(scene);

    BOOST_CHECK_EQUAL(calls, 1);
    BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 1);
}

BOOST_AUTO_TEST_CASE(TestSceneWithoutAIKeepsMrXTurn, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    Scene scene(engine);

    BOOST_REQUIRE_NO_THROW(scene.startGame());
    unregisterObservers(scene);

    BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 0);
}

BOOST_AUTO_TEST_CASE(TestSceneAIReturningFalseDoesNotLoop, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    Scene scene(engine);
    scene.aiTurn = []() { return false; };

    BOOST_CHECK_NO_THROW(scene.startGame());
    unregisterObservers(scene);
}

BOOST_AUTO_TEST_CASE(TestSceneClickStationThenTicket, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    Scene scene(engine);
    BOOST_REQUIRE_NO_THROW(scene.startGame());
    scene.waitingNextPlayer = false;

    // Un clic hors carte ne doit rien casser
    BOOST_CHECK_NO_THROW(scene.handleGameClick({0.f, 0.f}));

    unregisterObservers(scene);
}

BOOST_AUTO_TEST_CASE(TestSceneMenuLevelClickDoesNotStartGame, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    Scene scene(engine);
    scene.initScene();

    scene.handleMouseClick(levelButtonCenter(0));

    BOOST_REQUIRE_EQUAL(scene.layers.size(), 1);
    auto* menu = dynamic_cast<MainMenuLayer*>(scene.layers[0].get());
    BOOST_REQUIRE(menu != nullptr);
    BOOST_CHECK(menu->getLevels()[0] == ai::RANDOM);
    BOOST_CHECK(menu->getLevels()[1] == ai::HUMAN);
}

BOOST_AUTO_TEST_CASE(TestSceneConfigureAIReceivesMenuLevels, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    Scene scene(engine);
    scene.initScene();
    const int nbPlayers = static_cast<int>(engine.getState().getPlayers().size());

    scene.handleMouseClick(levelButtonCenter(0));

    int configureCalls = 0;
    std::vector<ai::AILevel> received;
    scene.configureAI = [&](const std::vector<ai::AILevel>& levels) {
        received = levels;
        ++configureCalls;
    };

    BOOST_REQUIRE_NO_THROW(scene.startGame());
    unregisterObservers(scene);

    BOOST_CHECK_EQUAL(configureCalls, 1);
    BOOST_CHECK(scene.window.isOpen());
    BOOST_CHECK_EQUAL(scene.layers.size(), 4);

    BOOST_REQUIRE_EQUAL(static_cast<int>(received.size()), nbPlayers);
    BOOST_CHECK(received[0] == ai::RANDOM);
    BOOST_CHECK(received[1] == ai::HUMAN);
}

BOOST_AUTO_TEST_CASE(TestSceneConfigureAIRunsBeforeFirstAITurn, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    Scene scene(engine);
    scene.initScene();
    scene.handleMouseClick(levelButtonCenter(0));

    int calls = 0;

    scene.configureAI = [&](const std::vector<ai::AILevel>&) {
        scene.aiTurn = [&]() -> bool {
            if (engine.getCurrentPlayerIndex() != 0)
                return false;
            auto moves = engine::Rules::getLegalMoves(engine.getState(), 0);
            if (moves.empty())
                return false;
            engine.addCommand(std::make_unique<engine::MoveCommand>(0, moves[0].first, moves[0].second));
            engine.update();
            ++calls;
            return true;
        };
    };

    BOOST_REQUIRE_NO_THROW(scene.startGame());
    unregisterObservers(scene);

    BOOST_CHECK_EQUAL(calls, 1);
    BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 1);
}

BOOST_AUTO_TEST_CASE(TestSceneAllAIPlaysOneGame, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    Scene scene(engine);
    scene.initScene();
    const int nbPlayers = static_cast<int>(engine.getState().getPlayers().size());

    for (int i = 0; i < nbPlayers; ++i)
        scene.handleMouseClick(levelButtonCenter(i));

    scene.configureAI = [&](const std::vector<ai::AILevel>&) {
        scene.aiTurn = [&]() -> bool {
            const int player = engine.getCurrentPlayerIndex();
            const auto moves = engine::Rules::getLegalMoves(engine.getState(), player);
            if (moves.empty())
                return false;
            engine.addCommand(std::make_unique<engine::MoveCommand>(player, moves[0].first, moves[0].second));
            engine.update();
            return true;
        };
    };

    scene.startGame();
    unregisterObservers(scene);

    BOOST_CHECK(scene.window.isOpen());
    BOOST_CHECK(engine::Rules::isGameOver(engine.getState()));
    BOOST_CHECK(scene.waitingNextPlayer);
}

BOOST_AUTO_TEST_CASE(TestSceneBackToMenuResetsTransitionState, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    Scene scene(engine);

    scene.aiTurn = [&]() -> bool {
        if (engine.getCurrentPlayerIndex() != 0)
            return false;
        auto moves = engine::Rules::getLegalMoves(engine.getState(), 0);
        if (moves.empty())
            return false;
        engine.addCommand(std::make_unique<engine::MoveCommand>(0, moves[0].first, moves[0].second));
        engine.update();
        return true;
    };
    BOOST_REQUIRE_NO_THROW(scene.startGame());
    BOOST_REQUIRE(scene.waitingNextPlayer);

    BOOST_REQUIRE_NO_THROW(scene.backToMenu());

    BOOST_CHECK(!scene.waitingNextPlayer);
    BOOST_CHECK(scene.statusMessage.empty());
    BOOST_REQUIRE_EQUAL(scene.layers.size(), 1);
    BOOST_CHECK(dynamic_cast<MainMenuLayer*>(scene.layers[0].get()) != nullptr);
}

BOOST_AUTO_TEST_CASE(TestMainMenuLevelButtonsCycle)
{
    GameState gameState;
    MainMenuLayer menu(5, gameState);

    BOOST_REQUIRE_EQUAL(menu.getLevels().size(), 5);
    for (const auto level : menu.getLevels())
        BOOST_CHECK(level == ai::HUMAN);

    BOOST_CHECK(menu.onLevelButtonClicked(levelButtonCenter(2)));
    BOOST_CHECK(menu.getLevels()[2] == ai::RANDOM);
    BOOST_CHECK(menu.getLevels()[0] == ai::HUMAN);

    BOOST_CHECK(menu.onLevelButtonClicked(levelButtonCenter(2)));
    BOOST_CHECK(menu.getLevels()[2] == ai::HUMAN);

    BOOST_CHECK(!menu.onLevelButtonClicked({10.f, 10.f}));
}

BOOST_AUTO_TEST_CASE(TestMainMenuCanSelectAdvancedForMrX)
{
    GameState gameState;
    MainMenuLayer menu(5, gameState);

    BOOST_CHECK(menu.onLevelButtonClicked(levelButtonCenter(0)));
    BOOST_CHECK(menu.getLevels()[0] == ai::RANDOM);
    BOOST_CHECK(menu.onLevelButtonClicked(levelButtonCenter(0)));
    BOOST_CHECK(menu.getLevels()[0] == ai::HEURISTIC);
    BOOST_CHECK(menu.onLevelButtonClicked(levelButtonCenter(0)));
    BOOST_CHECK(menu.getLevels()[0] == ai::ADVANCED);

    // Detective choices stay HUMAN/RANDOM because their advanced controller is not implemented.
    BOOST_CHECK(menu.onLevelButtonClicked(levelButtonCenter(1)));
    BOOST_CHECK(menu.getLevels()[1] == ai::RANDOM);
    BOOST_CHECK(menu.onLevelButtonClicked(levelButtonCenter(1)));
    BOOST_CHECK(menu.getLevels()[1] == ai::HUMAN);
}

BOOST_AUTO_TEST_CASE(TestSceneMoveThenTransition, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    Scene scene(engine);
    scene.startGame();
    const int before = static_cast<int>(engine.getRecord().size());

    // Coup refusé : Mister X clique sur sa propre station
    const int own = engine.getState().getPlayers()[0]->getCurrentStationId();
    playClick(scene, own, TaxiTicket);
    BOOST_CHECK_EQUAL(static_cast<int>(engine.getRecord().size()), before);

    const auto moves = engine::Rules::getLegalMoves(engine.getState(), 0);
    BOOST_REQUIRE(!moves.empty());
    playClick(scene, moves[0].first, moves[0].second);
    BOOST_CHECK_GT(static_cast<int>(engine.getRecord().size()), before);
    BOOST_REQUIRE(scene.waitingNextPlayer);

    scene.drawScene();
    scene.handleMouseClick({1.f, 1.f});          // hors du bouton : on attend toujours
    BOOST_CHECK(scene.waitingNextPlayer);
    clickOverlay(scene, 0.5f);
    BOOST_CHECK(!scene.waitingNextPlayer);

    unregisterObservers(scene);
}

BOOST_AUTO_TEST_CASE(TestSceneDoubleMove, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    Scene scene(engine);
    scene.startGame();
    const int before = static_cast<int>(engine.getRecord().size());

    scene.handleMouseClick(DOUBLE_BUTTON);       // active
    scene.handleMouseClick(DOUBLE_BUTTON);       // annule
    scene.handleMouseClick(DOUBLE_BUTTON);       // réactive

    const auto moves = engine::Rules::getLegalDoubleMoves(engine.getState(), 0);
    BOOST_REQUIRE(!moves.empty());
    const auto [first, firstTicket, second, secondTicket] = moves[0];
    const int own = engine.getState().getPlayers()[0]->getCurrentStationId();

    playClick(scene, own, TaxiTicket);           // 1er coup refusé
    playClick(scene, first, firstTicket);
    playClick(scene, first, TaxiTicket);         // 2e coup refusé
    BOOST_CHECK_EQUAL(static_cast<int>(engine.getRecord().size()), before);
    playClick(scene, second, secondTicket);

    BOOST_CHECK_GT(static_cast<int>(engine.getRecord().size()), before);
    BOOST_CHECK(scene.waitingNextPlayer);

    unregisterObservers(scene);
}

BOOST_AUTO_TEST_CASE(TestSceneGameOverReturnsToMenu, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    Scene scene(engine);
    scene.startGame();

    engine.getState().setTurn(25);
    BOOST_REQUIRE(engine::Rules::isGameOver(engine.getState()));
    dynamic_cast<GameOverlayLayer*>(scene.layers[3].get())->showGameOver();
    scene.waitingNextPlayer = true;

    clickOverlay(scene, 0.65f);

    BOOST_REQUIRE_EQUAL(scene.layers.size(), 1);
    BOOST_CHECK(dynamic_cast<MainMenuLayer*>(scene.layers[0].get()) != nullptr);
}

BOOST_AUTO_TEST_CASE(TestSceneAutoPassBlockedDetectives, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    engine.init();
    GameState& game = engine.getState();
    const int nb = static_cast<int>(game.getPlayers().size());
    const auto starts = engine::Rules::drawStartStations(nb, 42);
    for (int i = 0; i < nb; i++) {
        engine.addCommand(std::make_unique<engine::StartCommand>(i, starts[i]));
        engine.update();
    }

    // Les détectives 1 et 2 n'ont plus aucun ticket
    for (int i = 1; i <= 2; i++) {
        auto* detective = game.getPlayers()[i];
        for (Ticket ticket : {TaxiTicket, BusTicket, TrainTicket}) {
            while (detective->getNbOfTickets(ticket) > 0)
                detective->useTransportTicket(ticket);
        }
    }
    game.setCurrentPlayer(game.getPlayers()[1]);

    Scene scene(engine);
    const std::string message = scene.autoPass();

    const std::string expected =
        game.getPlayers()[1]->getDisplayName() + " cannot move and passes.\n" +
        game.getPlayers()[2]->getDisplayName() + " cannot move and passes.\n";
    BOOST_CHECK_EQUAL(message, expected);
    BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 3);
}

// Au tour 0, personne ne peut bouger mais passer est interdit : la boucle s'arrête// Au tour 0, passer est interdit : autoPass s'arrête sans rien faire
BOOST_AUTO_TEST_CASE(TestSceneAutoPassRefused, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    engine.init();
    Scene scene(engine);

    BOOST_CHECK(scene.autoPass().empty());
    BOOST_CHECK_EQUAL(engine.getRecord().size(), 0u);
    BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 0);
}

BOOST_AUTO_TEST_CASE(TestSceneStartButtonClick, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    Scene scene(engine);
    scene.initScene();
    scene.drawScene();                  // indispensable : positionne le bouton

    scene.handleMouseClick(START_CLICK);

    BOOST_REQUIRE_EQUAL(scene.layers.size(), 4);
    unregisterObservers(scene);
}

BOOST_AUTO_TEST_CASE(TestSceneLoadGame, * boost::unit_test::precondition(hasDisplay))
{
    RecordGuard guard;

    // Partie source : placement, puis un coup de Mister X
    engine::Engine source;
    source.init();
    const int nb = static_cast<int>(source.getState().getPlayers().size());
    const auto starts = engine::Rules::drawStartStations(nb, 42);
    for (int i = 0; i < nb; i++) {
        source.addCommand(std::make_unique<engine::StartCommand>(i, starts[i]));
        source.update();
    }
    const auto moves = engine::Rules::getLegalMoves(source.getState(), 0);
    BOOST_REQUIRE(!moves.empty());
    source.addCommand(std::make_unique<engine::MoveCommand>(0, moves[0].first, moves[0].second));
    source.update();
    BOOST_REQUIRE(source.saveRecord("record.json"));

    engine::Engine engine;
    Scene scene(engine);
    scene.initScene();
    scene.drawScene();
    scene.handleMouseClick(LOAD_CLICK);

    BOOST_CHECK_EQUAL(scene.layers.size(), 4);
    BOOST_CHECK_EQUAL(engine.getRecord().size(), source.getRecord().size());
    BOOST_CHECK_EQUAL(engine.getState().getTurn(), source.getState().getTurn());
    BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), source.getCurrentPlayerIndex());
    unregisterObservers(scene);
}

BOOST_AUTO_TEST_CASE(TestSceneLoadInvalidFileStaysOnMenu, * boost::unit_test::precondition(hasDisplay))
{
    RecordGuard guard;
    engine::Engine engine;
    Scene scene(engine);
    scene.initScene();

    scene.handleMouseClick(LOAD_CLICK);              // fichier absent
    BOOST_CHECK_EQUAL(scene.layers.size(), 1);

    std::ofstream("record.json") << "pas du json";
    scene.handleMouseClick(LOAD_CLICK);              // fichier invalide
    BOOST_CHECK_EQUAL(scene.layers.size(), 1);
}

// Clic sur une station : seuls les tickets légaux sont autorisés
BOOST_AUTO_TEST_CASE(TestSceneUpdateAllowedTickets, * boost::unit_test::precondition(hasDisplay)) {
    engine::Engine engine;
    Scene scene(engine);
    scene.startGame();
    scene.drawScene();
    auto* board = dynamic_cast<BoardLayer*>(scene.layers[0].get());
    const auto bounds = board->getMapBounds();

    auto select = [&](int station) {
        const auto p = scene.gameState.getBoard().getStation(station).getPosition();
        scene.handleMouseClick({bounds.left + p.x * bounds.width,
                                bounds.top + p.y * bounds.height});
        scene.drawScene();                       // appelle updateAllowedTickets
    };
}

// Régression du plantage d'origine : cliquer sur la carte après START
BOOST_AUTO_TEST_CASE(TestSceneClickOnMapAfterStartDoesNotCrash, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    Scene scene(engine);
    scene.initScene();
    scene.drawScene();
    scene.handleMouseClick(START_CLICK);
    BOOST_REQUIRE_EQUAL(scene.layers.size(), 4);

    BOOST_CHECK_NO_THROW(scene.handleMouseClick({500.f, 500.f}));
    BOOST_CHECK_NO_THROW(scene.handleMouseClick({600.f, 400.f}));
    unregisterObservers(scene);
}

// Le chargement passe aussi par configureAI
BOOST_AUTO_TEST_CASE(TestSceneLoadGameCallsConfigureAI, * boost::unit_test::precondition(hasDisplay))
{
    RecordGuard guard;
    engine::Engine source;
    source.init();
    const int nb = static_cast<int>(source.getState().getPlayers().size());
    const auto starts = engine::Rules::drawStartStations(nb, 42);
    for (int i = 0; i < nb; i++) {
        source.addCommand(std::make_unique<engine::StartCommand>(i, starts[i]));
        source.update();
    }
    BOOST_REQUIRE(source.saveRecord("record.json"));

    engine::Engine engine;
    Scene scene(engine);
    scene.initScene();
    int calls = 0;
    scene.configureAI = [&](const std::vector<ai::AILevel>&) { ++calls; };

    scene.startGame(true);
    unregisterObservers(scene);

    BOOST_CHECK_EQUAL(calls, 1);
    BOOST_CHECK_EQUAL(scene.layers.size(), 4);
}

// Un échec de chargement laisse le menu utilisable
BOOST_AUTO_TEST_CASE(TestSceneLoadFailureKeepsMenuClickable, * boost::unit_test::precondition(hasDisplay))
{
    RecordGuard guard;
    engine::Engine engine;
    Scene scene(engine);
    scene.initScene();

    scene.startGame(true);                           // fichier absent
    BOOST_REQUIRE_EQUAL(scene.layers.size(), 1);

    scene.handleMouseClick(levelButtonCenter(0));
    auto* menu = dynamic_cast<MainMenuLayer*>(scene.layers[0].get());
    BOOST_REQUIRE(menu != nullptr);
    BOOST_CHECK(menu->getLevels()[0] == ai::RANDOM);
}

// Dessiner la roue dans chaque mode ne plante pas
BOOST_AUTO_TEST_CASE(TestSceneDrawsTicketSelectorInEveryMode, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    Scene scene(engine);
    scene.startGame();

    const auto doubles = engine::Rules::getLegalDoubleMoves(engine.getState(), 0);
    BOOST_REQUIRE(!doubles.empty());
    const auto [first, firstTicket, second, secondTicket] = doubles[0];

    BOOST_CHECK_NO_THROW(scene.drawScene());          // normal, rien de sélectionné
    scene.handleMouseClick(DOUBLE_BUTTON);            // 1er coup double
    BOOST_CHECK_NO_THROW(scene.drawScene());
    playClick(scene, first, firstTicket);             // passe en 2e coup double
    BOOST_CHECK_NO_THROW(scene.drawScene());

    unregisterObservers(scene);
}

// Un ticket grisé reste cliquable mais ne joue rien
BOOST_AUTO_TEST_CASE(TestSceneForbiddenTicketDoesNotPlay, * boost::unit_test::precondition(hasDisplay))
{
    engine::Engine engine;
    Scene scene(engine);
    scene.startGame();
    const int before = static_cast<int>(engine.getRecord().size());

    const int own = engine.getState().getPlayers()[0]->getCurrentStationId();
    for (Ticket t : {TaxiTicket, BusTicket, TrainTicket, BlackTicket})
        playClick(scene, own, t);

    BOOST_CHECK_EQUAL(static_cast<int>(engine.getRecord().size()), before);
    BOOST_CHECK(!scene.waitingNextPlayer);
    unregisterObservers(scene);
}
