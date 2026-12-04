#include "Scene.h"

#include <iostream>
#include <random>
#include <string>
#include <vector>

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
#include "engine/PassCommand.h"
#include "engine/StartCommand.h"
#include "state/MrX.h"

namespace render {
    namespace {
        // getTransportFromSelection renvoie 0 = taxi, 1 = métro, 2 = bus, 3 = black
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

        // Police et bouton de l'écran de transition
        sf::Font sceneFont;
        bool sceneFontLoaded = false;

        sf::FloatRect nextButtonBounds(const sf::Vector2u& size)
        {
            const float width = 360.f;
            const float height = 80.f;
            return sf::FloatRect((size.x - width) / 2.f, size.y / 2.f + 40.f, width, height);
        }

        // Texte centré sur une position
        sf::Text centeredText(const std::string& utf8, unsigned int size, float x, float y)
        {
            sf::Text text(sf::String::fromUtf8(utf8.begin(), utf8.end()), sceneFont, size);
            text.setFillColor(sf::Color::White);
            sf::FloatRect b = text.getLocalBounds();
            text.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
            text.setPosition(x, y);
            return text;
        }

        // Nom d'un joueur pour les messages
        std::string playerLabel(state::Player* player)
        {
            if (player == nullptr) return "";
            if (dynamic_cast<state::MrX*>(player) != nullptr) return "Mister X";
            std::string color = player->getColor();
            if (color == "blue")   return "Blue detective";
            if (color == "red")    return "Red detective";
            if (color == "green")  return "Green detective";
            if (color == "yellow") return "Yellow detective";
            return color + " detective";
        }

        // Texte du gagnant quand la partie est finie
        std::string winnerText(state::GameState& gameState)
        {
            int capturer = engine::Rules::getCapturer(gameState);
            if (capturer >= 0)
                return playerLabel(gameState.getPlayers()[capturer])
                       + " caught Mister X! Detectives win.";
            return "Mister X wins!";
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
    engine(engine),
    gameState(engine.getState()),
    window(sf::VideoMode::getDesktopMode(), "Scotland Yard", sf::Style::Fullscreen),
    mode(MoveMode::NORMAL),
    firstDestination(0),
    firstTicket(state::TaxiTicket),
    infoLayer(nullptr)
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

        if (waitingNextPlayer)
            drawNextPlayerScreen();          // écran de transition ou de fin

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
            infoLayer = nullptr;
            mode = MoveMode::NORMAL;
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
                    if (engine::Rules::isGameOver(gameState))
                        backToMenu();
                    else
                        waitingNextPlayer = false;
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
                        if (isNextButtonClicked(mouseWorld))
                        {
                            if (engine::Rules::isGameOver(gameState))
                                backToMenu();
                            else
                                waitingNextPlayer = false;
                        }
                        continue;
                    }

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
        layers.push_back(std::move(playersLayer));
        layers.push_back(std::move(infoLayer));

        this->infoLayer = infoLayerPtr;
        mode = MoveMode::NORMAL;
        waitingNextPlayer = false;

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
        const unsigned int before = engine.getRecord().size();

        switch (mode)
        {
            case MoveMode::NORMAL:
                engine.addCommand(std::make_unique<engine::MoveCommand>(player, destination, ticket));
                engine.update();       // le moteur ignore un coup illégal
                if (engine.getRecord().size() > before)
                {
                    std::cout << playerLabel(gameState.getPlayers()[player])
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
    }

    // Tant que le joueur courant est bloqué, il passe automatiquement
    std::string Scene::autoPass()
    {
        std::string message;
        while (!engine::Rules::isGameOver(gameState))
        {
            int player = engine.getCurrentPlayerIndex();
            if (!engine::Rules::getLegalMoves(gameState, player).empty())
                break;                                    // il peut jouer

            unsigned int before = engine.getRecord().size();
            engine.addCommand(std::make_unique<engine::PassCommand>(player));
            engine.update();
            if (engine.getRecord().size() == before)
                break;                                    // sécurité : pass refusé

            std::string line = playerLabel(gameState.getPlayers()[player]) + " cannot move and passes.";
            std::cout << line << std::endl;
            message += line + "\n";
        }
        return message;
    }

    std::string Scene::nextPlayerName() const
    {
        return playerLabel(gameState.getCurrentPlayer());
    }

    // Écran entre deux tours, ou écran de fin de partie
    void Scene::drawNextPlayerScreen()
    {
        if (!sceneFontLoaded) {
            if (!sceneFont.loadFromFile(RESOURCE_DIR "/arial.ttf"))
                throw std::runtime_error("Failed to load arial.ttf");
            sceneFontLoaded = true;
        }

        const sf::Vector2u size = window.getSize();
        const float centerX = size.x / 2.f;
        const float centerY = size.y / 2.f;
        const bool over = engine::Rules::isGameOver(gameState);

        sf::RectangleShape overlay(sf::Vector2f(size.x, size.y));
        overlay.setFillColor(sf::Color(5, 16, 29, 235));
        window.draw(overlay);

        if (!statusMessage.empty())
            window.draw(centeredText(statusMessage, 24, centerX, centerY - 170.f));

        if (over)
        {
            window.draw(centeredText("Game over", 56, centerX, centerY - 90.f));
            window.draw(centeredText(winnerText(gameState), 32, centerX, centerY - 20.f));
        }
        else
        {
            window.draw(centeredText("End of turn", 48, centerX, centerY - 90.f));
            window.draw(centeredText(nextPlayerName() + "'s turn", 32, centerX, centerY - 20.f));
        }

        sf::FloatRect bounds = nextButtonBounds(size);
        sf::RectangleShape button(sf::Vector2f(bounds.width, bounds.height));
        button.setPosition(bounds.left, bounds.top);
        button.setFillColor(sf::Color(180, 30, 30));
        button.setOutlineThickness(3.f);
        button.setOutlineColor(sf::Color::White);
        window.draw(button);

        window.draw(centeredText(over ? "Main menu" : "Next player", 30,
                                 bounds.left + bounds.width / 2.f,
                                 bounds.top + bounds.height / 2.f));
        window.draw(centeredText("(or press Enter)", 18, centerX, bounds.top + bounds.height + 30.f));
    }

    bool Scene::isNextButtonClicked(sf::Vector2f position) const
    {
        return nextButtonBounds(window.getSize()).contains(position);
    }
}