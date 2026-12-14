//
// Created by 33651 on 15/10/2026.
//

#include "GameState.h"

#include "Detective.h"
#include "MrX.h"


state::GameState::GameState() {
    players.push_back(new MrX("white"));
    players.push_back(new Detective("blue"));
    players.push_back(new Detective("red"));
    players.push_back(new Detective("green"));
    players.push_back(new Detective("yellow"));
    // Positions initiales pour les tests
    players[0]->setCurrentStationId(5); // Mister X
    players[1]->setCurrentStationId(1); // Bleu
    players[2]->setCurrentStationId(2); // Rouge
    players[3]->setCurrentStationId(3); // Vert
    players[4]->setCurrentStationId(4); // Jaune

    current_player = players.front();   // Mister X commence
    turn = 0;
}

state::GameState::~GameState() {
    for (const auto p : players) {
        delete p;
    }
}

const state::Board & state::GameState::getBoard() const{
    return board;
}

int state::GameState::getTurn() const{
    return turn;
}

const std::vector<state::Player*>& state::GameState::getPlayers() const {
    return players;
}

state::Player* state::GameState::getCurrentPlayer() const{
    return current_player;
}

void state::GameState::setCurrentPlayer(Player* player) {
    if (current_player == player)
        return;
    current_player = player;
    notifyStateChanged();
}


void state::GameState::setStationTaken(int stationId, bool taken) {
    if (board.isStationTaken(stationId) == taken)
        return;
    board.setStationTaken(stationId, taken);
    notifyStateChanged();
}
void state::GameState::setTurn(int turnToSet) {
    if (turn == turnToSet)
        return;
    turn = turnToSet;
    notifyStateChanged();
}

void state::GameState::notifyStateChanged() {
    notifyObservers();
}

// GameState (sans notification : l'Engine notifie une seule fois)
void state::GameState::reset() {
    for (Player* p : players) p->reset();
    board.resetTaken();
}