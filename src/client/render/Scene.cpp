#include "Scene.h"

#include <filesystem>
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

        // Nouvelle partie : moteur remis à zéro + nouveau tirage des stations de départ
        void resetGame(engine::Engine& eng){
            eng.init();
            const auto nbPlayers = static_cast<int>(eng.getState().getPlayers().size());
            std::vector<int> starts =
                engine::Rules::drawStartStations(nbPlayers, std::random_device{}());
            for (int i = 0; i < nbPlayers; i++) {
                eng.addCommand(std::make_unique<engine::StartCommand>(i, starts[i]));
            }
            eng.update();
        }
    }

    Scene::Scene(engine::Engine& engine):
    window(sf::VideoMode::getDesktopMode(), "Scotland Yard", sf::Style::Fullscreen),
    gameState(engine.getState()),
    engine(engine),
    mode(NORMAL),
    firstDestination(0),
    firstTicket(state::TaxiTicket){
        waitingNextPlayer = false;
        statusMessage = "";
        const int nbPlayers = static_cast<int>(gameState.getPlayers().size());
        boardLayer = nullptr;
        playersLayer = nullptr;
        infoLayer = nullptr;
        overlayLayer = nullptr;
        auto mainMenu = std::make_unique<MainMenuLayer>(nbPlayers,gameState);
        mainMenuLayer = mainMenu.get();
        layers.push_back(std::move(mainMenu));

    }

    void Scene::initScene() const{
        for (auto& layer : layers) {
            layer->init();
        }
    }

    void Scene::drawScene(){
        window.clear(sf::Color(5,16,29));

        for (auto& layer : layers) {
            layer->draw(window);
        }

        if (boardLayer) {
            updateAllowedTickets();
            boardLayer->drawSelection(window);
        }
        window.display();
    }

    void Scene::runScene(){
        initScene();

        while (window.isOpen()) {
            handleEvents();
            drawScene();
        }
    }

    void Scene::unregisterObservers() const{
        for (auto& layer : layers)
        {
            if (auto* observer = dynamic_cast<state::Observer*>(layer.get()))
                gameState.removeObserver(observer);
        }
    }

    void Scene::startGame(bool fromFile){
        if (!mainMenuLayer)
            return;

        // Copie : le menu est détruit plus bas
        const std::vector<ai::AILevel> levels = mainMenuLayer->getLevels();

        if (configureAI) {
            configureAI(levels);   // doit être appelé avant runAI() en fin de startGame
        }
        unregisterObservers();
        if (!fromFile) {
            std::error_code ec;   // pas d'exception si record.json n'existe pas
            std::filesystem::copy_file("record.json", "record_backup.json",
                std::filesystem::copy_options::overwrite_existing, ec);
            resetGame(engine);
        }
        else if (!engine.loadRecord("record.json")) {
            std::cerr << "Impossible de charger record.json" << std::endl;
            return;                          // on reste sur le menu
        }

        boardLayer = nullptr;
        playersLayer = nullptr;
        infoLayer = nullptr;
        overlayLayer = nullptr;
        mainMenuLayer = nullptr;

        layers.clear();

        auto boardLayerPtr = std::make_unique<BoardLayer>(gameState);
        boardLayer = boardLayerPtr.get();

        auto playersLayerPtr = std::make_unique<PlayersLayer>(*boardLayerPtr,gameState);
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

        const bool aiPlayed = runAI();
        const bool passed = !autoPass().empty();
        if (aiPlayed || passed || engine::Rules::isGameOver(gameState)) {
            afterMoveAccepted();
        }
    }

    void Scene::backToMenu (){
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

        const int nbPlayers = static_cast<int>(gameState.getPlayers().size());
        auto mainMenu = std::make_unique<MainMenuLayer>(nbPlayers,gameState);
        mainMenuLayer = mainMenu.get();
        layers.push_back(std::move(mainMenu));

        initScene();
    };

    void Scene::handleTransitionClick(sf::Vector2f position){
        if (!overlayLayer->isButtonClicked(position)) {
            return;
        }

        if (engine::Rules::isGameOver(gameState)) {
            backToMenu();
        }
        else{
            waitingNextPlayer = false;
            overlayLayer->hide();
        }
    }

    void Scene::handleGameClick(sf::Vector2f position){
        if (infoLayer->isDoubleMoveButtonClicked(position)){
            if (mode == NORMAL){
                mode = DOUBLE_FIRST;
                infoLayer->setDoubleMoveMessage("Choose the 1st destination");
            }
            else
                cancelDoubleMove();

            return;
        }

        if (const auto ticket = boardLayer->getTicketFromSelection(position)) {
            onTicketChosen(boardLayer->getSelectedStationId(), *ticket);
        } else {
            boardLayer->selectStationAt(position);
        }
    }

    void Scene::handleMouseClick(sf::Vector2f position){
        if (waitingNextPlayer){
            handleTransitionClick(position);
            return;
        }

        if (mainMenuLayer) {                 // on est sur le menu
            if (mainMenuLayer->isStartButtonClicked(position)) {
                startGame();
            }
            else if (mainMenuLayer->isLoadButtonClicked(position)) {
                startGame(true);
            }
            else {
                mainMenuLayer->onLevelButtonClicked(position);
            }
            return;                          // ce return doit être DANS le if
        }

        handleGameClick(position);           // on est en partie
    }

    void Scene::handleEvents() {
        sf::Event event;

        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
                break;
            }

            if (event.type == sf::Event::Resized){
                sf::FloatRect visibleArea(
                    0.f, 0.f,
                    static_cast<float>(event.size.width),
                    static_cast<float>(event.size.height)
                );

                window.setView(sf::View(visibleArea));
            }

            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left){
                sf::Vector2i pixelPosition(event.mouseButton.x,event.mouseButton.y);

                sf::Vector2f mouseWorld =window.mapPixelToCoords(pixelPosition);

                handleMouseClick(mouseWorld);
            }
        }
    }

    void Scene::cancelDoubleMove(){
        mode = NORMAL;
        infoLayer->setDoubleMoveMessage("");
        infoLayer->setMoveMessage("");
    }

    void Scene::onTicketChosen(int destination, state::Ticket ticket){
        const int player = engine.getCurrentPlayerIndex();
        const unsigned int before = engine.getRecord().size();

        switch (mode){
            case MoveMode::NORMAL:{
                const auto error = engine::Rules::checkMove(gameState, player, destination, ticket);

                if (error != engine::MOVE_ALLOWED){
                    infoLayer->setMoveMessage(engine::Engine::describe(error));
                    break;
                }
                engine.addCommand(std::make_unique<engine::MoveCommand>(player, destination, ticket));
                engine.update();
                if (engine.getRecord().size() > before){
                    std::cout << gameState.getPlayers()[player]->getDisplayName()
                              << " -> " << destination << std::endl;
                    infoLayer->setMoveMessage("");
                    afterMoveAccepted();
                }
                break;
            }

            case MoveMode::DOUBLE_FIRST:{
                const auto error = engine::Rules::checkMove(gameState, player, destination, ticket);
                if (error != engine::MOVE_ALLOWED){
                    infoLayer->setMoveMessage(engine::Engine::describe(error));
                    break;
                }
                infoLayer->setMoveMessage("");
                firstDestination = destination;
                firstTicket = ticket;
                mode = MoveMode::DOUBLE_SECOND;
                infoLayer->setDoubleMoveMessage("Choose the 2nd destination");
                break;
            }

            case MoveMode::DOUBLE_SECOND:{
                const auto error = engine::Rules::checkDoubleMove(
                    gameState, player, firstDestination, firstTicket, destination, ticket);
                if (error != engine::MOVE_ALLOWED){
                    infoLayer->setMoveMessage(engine::Engine::describe(error));
                    break;
                }
                engine.addCommand(std::make_unique<engine::DoubleMoveCommand>(
                    player, firstDestination, firstTicket, destination, ticket));
                engine.update();
                cancelDoubleMove();
                if (engine.getRecord().size() > before){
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

        if (engine::Rules::isGameOver(gameState)) {
            overlayLayer->showGameOver();
        }
        else {
            std::string nextPlayerName = gameState.getCurrentPlayer()->getDisplayName();
            overlayLayer->showTurnTransition(nextPlayerName);
        }
    }

    // Tant que le joueur courant est bloqué, il passe automatiquement
    std::string Scene::autoPass() const{
        std::string message;
        while (!engine::Rules::isGameOver(gameState)){
            int player = engine.getCurrentPlayerIndex();
            if (!engine::Rules::getLegalMoves(gameState, player).empty()) {
                break;                                    // il peut jouer.
            }

            unsigned int before = engine.getRecord().size();
            engine.addCommand(std::make_unique<engine::PassCommand>(player));
            engine.update();
            if (engine.getRecord().size() == before) {
                break;                                    // sécurité : pass refusé
            }
            std::string line = gameState.getPlayers()[player]->getDisplayName()  + " cannot move and passes.";
            std::cout << line << std::endl;
            message += line + "\n";
        }
        return message;
    }

    bool Scene::runAI() const{
        bool played = false;
        while (aiTurn && !engine::Rules::isGameOver(gameState) && aiTurn()) {
            played = true;
        }
        return played;
    }

    void Scene::updateAllowedTickets() {
        if (!boardLayer) return;
        const int station = boardLayer->getSelectedStationId();
        if (station < 0) return;                       // aucune station sélectionnée

        const int player = engine.getCurrentPlayerIndex();
        std::set<state::Ticket> allowed;
        for (const state::Ticket ticket : {state::TaxiTicket, state::BusTicket,
                                           state::TrainTicket, state::BlackTicket}) {
            const auto error = (mode == DOUBLE_SECOND)
                ? engine::Rules::checkDoubleMove(gameState, player, firstDestination,
                                                 firstTicket, station, ticket)
                : engine::Rules::checkMove(gameState, player, station, ticket);
            if (error == engine::MOVE_ALLOWED) {
                allowed.insert(ticket);
            }
                                           }
        boardLayer->setAllowedTickets(allowed);
    }
}