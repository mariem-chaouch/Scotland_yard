#include "Scene.h"

#include <iostream>

#include "BoardLayer.h"
#include "GameOverLayer.h"
#include "InfoLayer.h"
#include "MainMenuLayer.h"
#include "PlayersLayer.h"
#include "engine/Rules.h"
#include "state/Observer.h"
#include "engine/Engine.h"
#include "engine/MoveCommand.h"
#include "engine/DoubleMoveCommand.h"
#include "state/MrX.h"

namespace render {
    namespace {
        // getTransportFromSelection renvoie 0 = taxi, 1 = métro, 2 = bus
        // (d'après le commentaire de BoardLayer.cpp). Ces valeurs ne suivent pas
        // l'ordre de state::Ticket (Taxi = 0, Bus = 1, Train = 2) : il faut convertir.
        state::Ticket ticketFromSelection(int selection)
        {
            switch (selection)
            {
                case 0:  return state::TaxiTicket;
                case 1:  return state::TrainTicket;
                case 3:  return state::BlackTicket;
                default: return state::BusTicket;
            }
        }
    }

    Scene::Scene(engine::Engine& engine):
    engine(engine),
    gameState(engine.getState()),
    window(sf::VideoMode::getDesktopMode(), "Scotland Yard", sf::Style::Fullscreen),
    mode(MoveMode::NORMAL),
    firstDestination(0),
    firstTicket(state::TaxiTicket),
    infoLayer(nullptr)
    {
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

        window.display();
    }
    void Scene::runScene()
    {
        initScene();
        while (window.isOpen()) {
            sf::Event event;

            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    window.close();
                }
                /*if (event.type == sf::Event::Resized)
                {
                    constexpr float aspectRatio = 16.f / 9.f;

                    unsigned int width = event.size.width;
                    unsigned int height = event.size.height;

                    if (static_cast<float>(width) / height > aspectRatio)
                        width = static_cast<unsigned int>(height * aspectRatio);
                    else
                        height = static_cast<unsigned int>(width / aspectRatio);

                    window.setSize({width, height});
                }*/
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

                    // Check if we are in the main menu
                    auto* menuLayer = dynamic_cast<MainMenuLayer*>(layers[0].get());

                    if (menuLayer)
                    {
                        if (menuLayer->isStartButtonClicked(mouseWorld))
                        {
                            startGame();
                        }
                    }
                    else
                    {
                        // We are in the game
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
                            auto* boardLayer = dynamic_cast<BoardLayer*>(layers[0].get());
                            if (boardLayer)
                            {
                                auto* mrx = dynamic_cast<state::MrX*>(gameState.getCurrentPlayer());
                                boardLayer->setBlackTicketEnabled(mrx && mrx->getNbOfTickets(state::BlackTicket) > 0);

                                int selection = boardLayer->getTransportFromSelection(mouseWorld);
                                if (selection != -1)
                                {
                                    // Un transport vient d'être choisi sur la roue de la station sélectionnée
                                    onTicketChosen(boardLayer->getSelectedStationId(),
                                                   ticketFromSelection(selection));
                                }
                                else
                                    boardLayer->selectStationAt(mouseWorld);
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

        auto boardLayer = std::make_unique<BoardLayer>(gameState.getBoard());
        BoardLayer* boardLayerPtr = boardLayer.get();
        auto infoLayer = std::make_unique<InfoLayer>(gameState);
        auto playersLayer = std::make_unique<PlayersLayer>(gameState, *boardLayerPtr);

        auto* playersLayerPtr = playersLayer.get();
        auto* infoLayerPtr = infoLayer.get();

        layers.push_back(std::move(boardLayer));
        //layers.push_back(std::move(playersLayer));
        layers.push_back(std::move(infoLayer));

        this->infoLayer = infoLayerPtr;     // le membre de Scene
        mode = MoveMode::NORMAL;

        initScene();
        gameState.addObserver(playersLayerPtr);
        gameState.addObserver(infoLayerPtr);

        playersLayerPtr->update();
        infoLayerPtr->update();
    }

    void Scene::cancelDoubleMove()
    {
        mode = MoveMode::NORMAL;
        infoLayer->setDoubleMoveMessage("");
    }

    void Scene::onTicketChosen(int destination, state::Ticket ticket)
    {
        const int player = engine.getCurrentPlayerIndex();

        switch (mode)
        {
            case MoveMode::NORMAL:
                engine.addCommand(std::make_unique<engine::MoveCommand>(player, destination, ticket));
                engine.update();       // le moteur ignore un coup illégal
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
                    auto* mrx = dynamic_cast<state::MrX*>(gameState.getPlayers()[0]);
                    std::cout << "MrX réel : " << mrx->getCurrentStationId()
                              << " | dernière position connue : " << mrx->getLastKnownStationId()
                              << " | station cliquée : " << destination << std::endl;
                    cancelDoubleMove();
                }
                else
                    infoLayer->setDoubleMoveMessage("Illegal double move, choose the 2nd destination again");
                break;
        }
    }
}
