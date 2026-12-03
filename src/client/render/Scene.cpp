#include <functional>
#include "Scene.h"

#include <iostream>
#include <string>

#include "BoardLayer.h"
#include "GameOverLayer.h"
#include "InfoLayer.h"
#include "MainMenuLayer.h"
#include "PlayersLayer.h"
#include "state/MrX.h"
#include "state/Observer.h"

namespace render {

    // Police et bouton de l'écran « Joueur suivant »
    static sf::Font sceneFont;
    static bool sceneFontLoaded = false;

    // Position du bouton : centré, sous le milieu de l'écran
    static sf::FloatRect nextButtonBounds(const sf::Vector2u& size)
    {
        const float width = 360.f;
        const float height = 80.f;
        return sf::FloatRect((size.x - width) / 2.f, size.y / 2.f + 40.f, width, height);
    }

    // Texte UTF-8 (pour les accents) centré sur une position
    static sf::Text centeredText(const std::string& utf8, unsigned int size, float x, float y)
    {
        sf::Text text(sf::String::fromUtf8(utf8.begin(), utf8.end()), sceneFont, size);
        text.setFillColor(sf::Color::White);
        sf::FloatRect b = text.getLocalBounds();
        text.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
        text.setPosition(x, y);
        return text;
    }

    Scene::Scene(state::GameState& gameState):
        gameState(gameState),
    window(sf::VideoMode::getDesktopMode(),
   "Scotland Yard",
   sf::Style::Fullscreen) {
        //window.setFramerateLimit(60);
        waitingNextPlayer = false;
        layers.push_back(std::make_unique<MainMenuLayer>());
        //layers.push_back(std::make_unique<GameOverLayer>());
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
            drawNextPlayerScreen();          // écran de transition par-dessus le jeu

        window.display();
    }

    // Nom lisible du joueur dont c'est maintenant le tour
    std::string Scene::nextPlayerName() const
    {
        state::Player* player = gameState.getCurrentPlayer();
        if (player == nullptr)
            return "";
        if (dynamic_cast<state::MrX*>(player) != nullptr)
            return "Mister X";

        std::string color = player->getColor();
        if (color == "blue")   return "Blue detective";
        if (color == "red")    return "Red detective";
        if (color == "green")  return "Green detective";
        if (color == "yellow") return "Yellow detective";
        return color + " detective";
    }

    // Écran « Tour terminé » : cache le jeu et affiche le bouton « Joueur suivant »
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

        // Fond presque opaque : le joueur suivant ne voit pas ce que le précédent a fait
        sf::RectangleShape overlay(sf::Vector2f(size.x, size.y));
        overlay.setFillColor(sf::Color(5, 16, 29, 235));
        window.draw(overlay);
        if (!statusMessage.empty())
            window.draw(centeredText(statusMessage, 24, centerX, centerY - 170.f));
        window.draw(centeredText("End of turn", 48, centerX, centerY - 90.f));
        window.draw(centeredText(nextPlayerName() + "'s turn", 32, centerX, centerY - 20.f));

        // Bouton
        sf::FloatRect bounds = nextButtonBounds(size);
        sf::RectangleShape button(sf::Vector2f(bounds.width, bounds.height));
        button.setPosition(bounds.left, bounds.top);
        button.setFillColor(sf::Color(180, 30, 30));
        button.setOutlineThickness(3.f);
        button.setOutlineColor(sf::Color::White);
        window.draw(button);

        window.draw(centeredText("Next player", 30,
                                 bounds.left + bounds.width / 2.f,
                                 bounds.top + bounds.height / 2.f));

        window.draw(centeredText("(or press Enter)", 18, centerX, bounds.top + bounds.height + 30.f));
    }

    bool Scene::isNextButtonClicked(sf::Vector2f position) const
    {
        return nextButtonBounds(window.getSize()).contains(position);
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

                if (event.type == sf::Event::Resized)
                {
                    sf::FloatRect visibleArea(
                        0.f, 0.f,
                        static_cast<float>(event.size.width),
                        static_cast<float>(event.size.height)
                    );

                    window.setView(sf::View(visibleArea));
                }

                // Écran de transition : la touche Entrée passe au joueur suivant
                if (waitingNextPlayer && event.type == sf::Event::KeyPressed
                    && event.key.code == sf::Keyboard::Enter)
                {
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

                    // Écran de transition : seul le bouton « Joueur suivant » réagit
                    if (waitingNextPlayer)
                    {
                        if (isNextButtonClicked(mouseWorld))
                            waitingNextPlayer = false;
                        continue;
                    }

                    // Menu principal ?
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
                        // En jeu
                        auto* boardLayer = dynamic_cast<BoardLayer*>(layers[0].get());

                        if (boardLayer)
                        {
                            int transport = boardLayer->getTransportFromSelection(mouseWorld);

                            if (transport != -1)
                            {
                                // 2e clic : le joueur a choisi son transport dans la roue
                                state::Ticket ticket;
                                switch (transport)
                                {
                                    case 0:  ticket = state::TaxiTicket;  break;
                                    case 1:  ticket = state::TrainTicket; break;
                                    default: ticket = state::BusTicket;   break;
                                }

                                int station = boardLayer->getSelectedStation();

                                // Le client envoie la MoveCommand au moteur ;
                                // si le coup est accepté, on affiche l'écran « Joueur suivant »
                                if (onMove && station > 0 && onMove(station, ticket))
                                    waitingNextPlayer = true;
                            }
                            else
                            {
                                // 1er clic : choix de la station (affiche la roue des transports)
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
            {
                gameState.removeObserver(observer);
            }
        }
        layers.clear();
        //Create BoardLayer
        auto boardLayer = std::make_unique<BoardLayer>(gameState.getBoard());
        BoardLayer* boardLayerPtr = boardLayer.get();
        // Create InfoLayer
        auto infoLayer = std::make_unique<InfoLayer>(gameState);
        // Create PlayersLayer
        auto playersLayer = std::make_unique<PlayersLayer>(gameState, *boardLayerPtr);

        // Keep pointers for observer registration
        auto* playersLayerPtr = playersLayer.get();
        auto* infoLayerPtr = infoLayer.get();

        // Transfer ownership to Scene
        layers.push_back(std::move(boardLayer));
        layers.push_back(std::move(playersLayer));
        layers.push_back(std::move(infoLayer));

        initScene();
        // Register observers
        gameState.addObserver(playersLayerPtr);
        gameState.addObserver(infoLayerPtr);

        // Initial update
        playersLayerPtr->update();
        infoLayerPtr->update();
    }
}