#include "Scene.h"

#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "BoardLayer.h"
#include "GameOverlayLayer.h"
#include "InfoLayer.h"
#include "MainMenuLayer.h"
#include "PlayersLayer.h"
#include "engine/Rules.h"
#include "state/Observer.h"
#include "engine/Engine.h"
#include "engine/MoveCommand.h"
#include "engine/DoubleMoveCommand.h"
#include "engine/PassCommand.h"
#include "engine/StartCommand.h"
#include "state/MrX.h"

namespace render {

    namespace {

        BoardLayer* boardLayer = nullptr;
        PlayersLayer* playersLayer = nullptr;
        InfoLayer* infoLayer = nullptr;
        GameOverlayLayer* overlayLayer = nullptr;
        MainMenuLayer* mainMenuLayer = nullptr;

        // getTransportFromSelection renvoie 0 = taxi, 1 = black, 2 = bus, 3 = Train
        state::Ticket ticketFromSelection(int selection)
        {
            switch (selection)
            {
                case 0: return state::TaxiTicket;
                case 1: return state::BlackTicket;
                case 2: return state::BusTicket;
                case 3: return state::TrainTicket;
                default:
                    throw std::invalid_argument("Invalid transport selection");
            }
        }

        // Nouvelle partie : moteur remis à zéro + nouveau tirage des stations de départ
        void resetGame(engine::Engine& eng)
        {
            eng.init();
            int nbPlayers = eng.getState().getPlayers().size();
            std::vector<int> starts =
                engine::Rules::drawStartStations(nbPlayers, std::random_device{}());
            for (int i = 0; i < nbPlayers; i++)
                eng.addCommand(std::make_unique<engine::StartCommand>(i, starts[i]));
            eng.update();
        }
    }

    Scene::Scene(engine::Engine& engine):
    window(sf::VideoMode::getDesktopMode(), "Scotland Yard", sf::Style::Fullscreen),
    gameState(engine.getState()),
    engine(engine),
    mode(NORMAL),
    firstDestination(0),
    firstTicket(state::TaxiTicket)
    {
        waitingNextPlayer = false;
        statusMessage = "";
        auto mainMenu = std::make_unique<MainMenuLayer>();
        mainMenuLayer = mainMenu.get();
        layers.push_back(std::move(mainMenu));
    }

    void Scene::initScene()
    {
        for (auto& layer : layers) {
            layer->init();
        }
    }

    void Scene::drawScene()
    {
        window.clear(sf::Color(5,16,29));

        for (auto& layer : layers) {
            layer->draw(window);
        }

        if (!layers.empty()) {
            if (boardLayer)
                boardLayer->drawSelection(window);
        }

        window.display();
    }

    void Scene::runScene()
    {
        initScene();

        // Retour au menu principal avec une nouvelle partie prête

        while (window.isOpen()) {
            sf::Event event;

            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    window.close();
                }

                if (event.type == sf::Event::Resized)
                {
                    sf::FloatRect visibleArea(
                        0.f, 0.f,
                        static_cast<float>(event.size.width),
                        static_cast<float>(event.size.height)
                    );

                    window.setView(sf::View(visibleArea));
                }

                if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
                {
                    sf::Vector2i pixelPosition(
                        event.mouseButton.x,
                        event.mouseButton.y
                    );

                    sf::Vector2f mouseWorld =
                        window.mapPixelToCoords(pixelPosition);

                    handleMouseClick(mouseWorld);
                }
            }

            //avoid attempting to render after closing the window
            if (!window.isOpen())
                break;

            drawScene();
        }
    }

    void Scene::unregisterObservers()
    {
        for (auto& layer : layers)
        {
            if (auto* observer = dynamic_cast<state::Observer*>(layer.get()))
                gameState.removeObserver(observer);
        }
    }

    void Scene::startGame()
    {
        unregisterObservers();

        boardLayer = nullptr;
        playersLayer = nullptr;
        infoLayer = nullptr;
        overlayLayer = nullptr;
        mainMenuLayer = nullptr;

        layers.clear();

        auto boardLayerPtr = std::make_unique<BoardLayer>(gameState);
        boardLayer = boardLayerPtr.get();

        auto playersLayerPtr = std::make_unique<PlayersLayer>(gameState, *boardLayerPtr);
        playersLayer = playersLayerPtr.get();

        auto infoLayerPtr = std::make_unique<InfoLayer>(gameState);
        infoLayer = infoLayerPtr.get();

        auto overlayLayerPtr = std::make_unique<GameOverlayLayer>(gameState);
        overlayLayer = overlayLayerPtr.get();

        layers.push_back(std::move(boardLayerPtr));
        layers.push_back(std::move(playersLayerPtr));
        layers.push_back(std::move(infoLayerPtr));
        layers.push_back(std::move(overlayLayerPtr));

        mode = NORMAL;
        waitingNextPlayer = false;

        initScene();
        gameState.addObserver(playersLayer);
        gameState.addObserver(infoLayer);

        playersLayer->update();
        infoLayer->update();
    }

    void Scene::backToMenu ()
    {
        unregisterObservers();

        boardLayer = nullptr;
        playersLayer = nullptr;
        infoLayer = nullptr;
        overlayLayer = nullptr;
        mainMenuLayer = nullptr;

        layers.clear();
        mode = NORMAL;
        waitingNextPlayer = false;
        statusMessage = "";

        resetGame(engine);

        auto mainMenu = std::make_unique<MainMenuLayer>();
        mainMenuLayer = mainMenu.get();
        layers.push_back(std::move(mainMenu));

        initScene();
    };

    void Scene::handleTransitionClick(sf::Vector2f position)
    {

        if (!overlayLayer->isButtonClicked(position))
            return;

        if (engine::Rules::isGameOver(gameState))
            backToMenu();
        else
        {
            waitingNextPlayer = false;
            overlayLayer->hide();
        }
    }

    void Scene::handleGameClick(sf::Vector2f position)
    {
        if (infoLayer->isDoubleMoveButtonClicked(position))
        {
            if (mode == NORMAL)
            {
                mode = DOUBLE_FIRST;
                infoLayer->setDoubleMoveMessage("Choose the 1st destination");
            }
            else
                cancelDoubleMove();

            return;
        }

        int selection = boardLayer->getTransportFromSelection(position);

        if (selection != -1)
        {
            onTicketChosen(
                boardLayer->getSelectedStationId(),
                ticketFromSelection(selection)
            );
        }
        else
            boardLayer->selectStationAt(position);
    }

    void Scene::handleMouseClick(sf::Vector2f position)
    {
        if (waitingNextPlayer)
        {
            handleTransitionClick(position);
            return;
        }

        if (mainMenuLayer)
        {
            if (mainMenuLayer->isStartButtonClicked(position))
                startGame();
            return;
        }

        handleGameClick(position);
    }

    void Scene::cancelDoubleMove()
    {
        mode = NORMAL;
        infoLayer->setDoubleMoveMessage("");
    }

    void Scene::onTicketChosen(int destination, state::Ticket ticket)
    {
        const int player = engine.getCurrentPlayerIndex();
        const unsigned int before = engine.getRecord().size();

        switch (mode)
        {
            case MoveMode::NORMAL:
                engine.addCommand(std::make_unique<engine::MoveCommand>(player, destination, ticket));
                engine.update();       // le moteur ignore un coup illégal
                if (engine.getRecord().size() > before)
                {
                    std::cout << gameState.getPlayers()[player]->getDisplayName()
                              << " -> " << destination << std::endl;
                    afterMoveAccepted();
                }
                else
                    std::cout << "Move refused: " << destination << std::endl;
                break;

            case MoveMode::DOUBLE_FIRST:
                if (!engine::Rules::isLegalMove(gameState, player, destination, ticket))
                {
                    infoLayer->setDoubleMoveMessage("Illegal move, choose the 1st destination again");
                    break;
                }
                firstDestination = destination;
                firstTicket = ticket;
                mode = MoveMode::DOUBLE_SECOND;

                infoLayer->setDoubleMoveMessage("Choose the 2nd destination");
                break;

            case MoveMode::DOUBLE_SECOND:
                if (engine::Rules::isLegalDoubleMove(gameState, player,
                        firstDestination, firstTicket, destination, ticket))
                {
                    engine.addCommand(std::make_unique<engine::DoubleMoveCommand>(
                        player, firstDestination, firstTicket, destination, ticket));
                    engine.update();
                    cancelDoubleMove();
                    if (engine.getRecord().size() > before)
                    {
                        std::cout << "Mister X double move -> " << firstDestination
                                  << " -> " << destination << std::endl;
                        afterMoveAccepted();
                    }
                }
                else
                    infoLayer->setDoubleMoveMessage("Illegal double move, choose the 2nd destination again");
                break;
        }
    }

    // Après un coup accepté : les joueurs bloqués passent, puis écran de transition
    void Scene::afterMoveAccepted()
    {
        statusMessage = autoPass();
        waitingNextPlayer = true;

        if (engine::Rules::isGameOver(gameState))
            overlayLayer->showGameOver();
        else {
            std::string nextPlayerName = gameState.getCurrentPlayer()->getDisplayName();
            overlayLayer->showTurnTransition(nextPlayerName);
        }
    }

    // Tant que le joueur courant est bloqué, il passe automatiquement
    std::string Scene::autoPass()
    {
        std::string message;
        while (!engine::Rules::isGameOver(gameState))
        {
            int player = engine.getCurrentPlayerIndex();
            if (!engine::Rules::getLegalMoves(gameState, player).empty())
                break;                                    // il peut jouer.

            unsigned int before = engine.getRecord().size();
            engine.addCommand(std::make_unique<engine::PassCommand>(player));
            engine.update();
            if (engine.getRecord().size() == before)
                break;                                    // sécurité : pass refusé

            std::string line = gameState.getPlayers()[player]->getDisplayName()  + " cannot move and passes.";
            std::cout << line << std::endl;
            message += line + "\n";
        }
        return message;
    }
}