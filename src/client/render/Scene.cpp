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
#include "TransportSelection.h"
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

        std::string describe(engine::MoveError error)
        {
            switch (error)
            {
                case engine::GAME_NOT_STARTED:    return "The game has not started";
                case engine::UNKNOWN_PLAYER:      return "Unknown player";
                case engine::NOT_CONNECTED:       return "These stations are not connected";
                case engine::WRONG_TICKET:        return "No link between them with this ticket";
                case engine::NO_TICKET_LEFT:      return "No ticket left for this transport";
                case engine::STATION_OCCUPIED:    return "Station occupied by a detective";
                case engine::NO_DOUBLE_TICKET:    return "No double ticket left";
                case engine::DOUBLE_ON_LAST_TURN: return "No double move on the last turn";
                case engine::NOT_ENOUGH_BLACK:    return "Two black moves need 2 black tickets";
                case engine::NOT_MRX:             return "Only Mister X can double move";
                default:                          return "";
            }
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
        layers.push_back(std::make_unique<MainMenuLayer>());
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
            if (auto* boardLayer = dynamic_cast<BoardLayer*>(layers[0].get()))
                boardLayer->drawSelection(window);
        }

        window.display();
    }

    void Scene::runScene()
    {
        initScene();

        // Retour au menu principal avec une nouvelle partie prête
        auto backToMenu = [this]()
        {
            for (auto& layer : layers)
            {
                if (auto* observer = dynamic_cast<state::Observer*>(layer.get()))
                    gameState.removeObserver(observer);
            }
            layers.clear();
            mode = NORMAL;
            waitingNextPlayer = false;
            statusMessage = "";

            resetGame(engine);

            layers.push_back(std::make_unique<MainMenuLayer>());
            initScene();
        };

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

                // Touche Entrée : joueur suivant, ou retour au menu si la partie est finie
                if (waitingNextPlayer && event.type == sf::Event::KeyPressed
                    && event.key.code == sf::Keyboard::Enter)
                {
                    auto* gameOverlay = dynamic_cast<GameOverlayLayer*>(layers[3].get());
                    if (engine::Rules::isGameOver(gameState))
                    {
                        backToMenu();
                    }
                    else
                    {
                        waitingNextPlayer = false;
                        gameOverlay->hide();
                    }
                    continue;
                }

                if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
                {
                    sf::Vector2i pixelPosition(
                        event.mouseButton.x,
                        event.mouseButton.y
                    );

                    sf::Vector2f mouseWorld =
                        window.mapPixelToCoords(pixelPosition);

                    // Écran de transition : seul le bouton réagit
                    if (waitingNextPlayer)
                    {
                        auto* gameOverlay = dynamic_cast<GameOverlayLayer*>(layers[3].get());
                        if (gameOverlay->isButtonClicked(mouseWorld))
                        {
                            if (engine::Rules::isGameOver(gameState))
                            {
                                backToMenu();
                            }
                            else
                            {
                                waitingNextPlayer = false;
                                gameOverlay->hide();
                            }
                        }

                        continue;
                    }

                    // Check if we are in the main menu
                    if (auto* menuLayer = dynamic_cast<MainMenuLayer*>(layers[0].get()))
                    {
                        if (menuLayer->isStartButtonClicked(mouseWorld))
                        {
                            startGame();
                        }
                    }
                    else
                    {
                        // We are in the game
                        auto* infoLayer = dynamic_cast<InfoLayer*>(layers[2].get());
                        if (infoLayer->isDoubleMoveButtonClicked(mouseWorld))
                        {
                            if (mode == MoveMode::NORMAL)
                            {
                                mode = MoveMode::DOUBLE_FIRST;
                                infoLayer->setDoubleMoveMessage("Choose the 1st destination");
                            }
                            else
                                cancelDoubleMove();
                        }
                        else
                        {
                            if (auto* boardLayer = dynamic_cast<BoardLayer*>(layers[0].get()))
                            {
                                int selection = boardLayer->getTransportFromSelection(mouseWorld);
                                if (selection != -1)
                                {
                                    const bool isMrX = dynamic_cast<state::MrX*>(
                                        gameState.getCurrentPlayer()) != nullptr;
                                    const auto ticket = ticketForWheelSector(selection, isMrX);
                                    if (ticket)
                                        onTicketChosen(boardLayer->getSelectedStationId(), *ticket);
                                }
                                else if (boardLayer->selectStationAt(mouseWorld))
                                {
                                    infoLayer->setMoveMessage("");
                                }
                            }
                        }
                    }
                }
            }
            drawScene();
        }
    }

    void Scene::startGame()
    {
        // Unregister previous observers
        for (auto& layer : layers)
        {
            if (auto* observer = dynamic_cast<state::Observer*>(layer.get()))
                gameState.removeObserver(observer);
        }

        layers.clear();

        // The engine starts in turn 0, which is reserved for placement.
        // Complete the placements before allowing normal moves.
        resetGame(engine);

        auto boardLayer = std::make_unique<BoardLayer>(gameState);
        BoardLayer* boardLayerPtr = boardLayer.get();

        auto playersLayer = std::make_unique<PlayersLayer>(gameState, *boardLayerPtr);
        auto* playersLayerPtr = playersLayer.get();

        auto infoLayer = std::make_unique<InfoLayer>(gameState);
        auto* infoLayerPtr = infoLayer.get();

        auto overlay = std::make_unique<GameOverlayLayer>(gameState);

        layers.push_back(std::move(boardLayer));
        layers.push_back(std::move(playersLayer));
        layers.push_back(std::move(infoLayer));
        layers.push_back(std::move(overlay));

        mode = NORMAL;
        waitingNextPlayer = false;

        initScene();
        gameState.addObserver(playersLayerPtr);
        gameState.addObserver(infoLayerPtr);

        playersLayerPtr->update();
        infoLayerPtr->update();

        if (runAI()) {
            afterMoveAccepted();
        }
    }

    void Scene::cancelDoubleMove()
    {
        mode = NORMAL;
        auto* infoLayer = dynamic_cast<InfoLayer*>(layers[2].get());
        infoLayer->setDoubleMoveMessage("");
        infoLayer->setMoveMessage("");
    }

    void Scene::onTicketChosen(int destination, state::Ticket ticket)
    {
        const int player = engine.getCurrentPlayerIndex();
        const unsigned int before = engine.getRecord().size();

        auto* infoLayer = dynamic_cast<InfoLayer*>(layers[2].get());

        switch (mode)
{
    case MoveMode::NORMAL:
    {
        const auto error = engine::Rules::checkMove(gameState, player, destination, ticket);
        if (error != engine::MOVE_ALLOWED)
        {
            infoLayer->setMoveMessage(describe(error));
            break;
        }
        engine.addCommand(std::make_unique<engine::MoveCommand>(player, destination, ticket));
        engine.update();
        if (engine.getRecord().size() > before)
        {
            std::cout << gameState.getPlayers()[player]->getDisplayName()
                      << " -> " << destination << std::endl;
            infoLayer->setMoveMessage("");
            afterMoveAccepted();
        }
        break;
    }

    case MoveMode::DOUBLE_FIRST:
    {
        const auto error = engine::Rules::checkMove(gameState, player, destination, ticket);
        if (error != engine::MOVE_ALLOWED)
        {
            infoLayer->setMoveMessage(describe(error));
            break;
        }
        infoLayer->setMoveMessage("");
        firstDestination = destination;
        firstTicket = ticket;
        mode = MoveMode::DOUBLE_SECOND;
        infoLayer->setDoubleMoveMessage("Choose the 2nd destination");
        break;
    }

    case MoveMode::DOUBLE_SECOND:
    {
        const auto error = engine::Rules::checkDoubleMove(
            gameState, player, firstDestination, firstTicket, destination, ticket);
        if (error != engine::MOVE_ALLOWED)
        {
            infoLayer->setMoveMessage(describe(error));
            break;
        }
        engine.addCommand(std::make_unique<engine::DoubleMoveCommand>(
            player, firstDestination, firstTicket, destination, ticket));
        engine.update();
        cancelDoubleMove();
        if (engine.getRecord().size() > before)
        {
            std::cout << "Mister X double move -> " << firstDestination
                      << " -> " << destination << std::endl;
            infoLayer->setMoveMessage("");
            afterMoveAccepted();
        }
        break;
    }
}
    }

    // Après un coup accepté : les joueurs bloqués passent, puis écran de transition
    void Scene::afterMoveAccepted()
    {
        statusMessage.clear();
        bool progressed;
        do {
            progressed = runAI();
            std::string passes = autoPass();
            statusMessage += passes;
            progressed = progressed || !passes.empty();
        } while (progressed && !engine::Rules::isGameOver(gameState));
        waitingNextPlayer = true;

        auto* gameOverlay = dynamic_cast<GameOverlayLayer*>(layers[3].get());
        if (engine::Rules::isGameOver(gameState))
            gameOverlay->showGameOver();
        else {
            std::string nextPlayerName = gameState.getCurrentPlayer()->getDisplayName();
            gameOverlay->showTurnTransition(nextPlayerName);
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

    bool Scene::runAI()
    {
        bool played = false;
        while (aiTurn && !engine::Rules::isGameOver(gameState) && aiTurn())
            played = true;
        return played;
    }
}
