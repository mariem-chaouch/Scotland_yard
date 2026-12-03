#include <iostream>
#include <fstream>
#include <random>
#include <memory>
#include <string>
#include "render.h"
// The following lines are here to check that SFML is installed and working
#include <SFML/Graphics.hpp>

// LCOV_EXCL_START
void testSFML() {
    sf::Texture texture;
}
// LCOV_EXCL_STOP

#include <state.h>
#include <engine.h>

using namespace std;
using namespace state;
using namespace render;
// Nom lisible d'un ticket
static string ticketName(Ticket t) {
    switch (t) {
        case TaxiTicket:  return "Taxi";
        case BusTicket:   return "Bus";
        case TrainTicket: return "Metro";
        case BlackTicket: return "Black";
        default:          return "?";
    }
}

// Nom lisible d'un joueur : 0 = Mister X, puis les détectives
static string playerName(int i) {
    return (i == 0) ? "Mister X" : "Detective " + to_string(i);
}
// Mode "render" : la fenêtre graphique (travail d'Adam)
// Mode "render" : tour 0 avec le moteur, puis affichage
// Affiche les coups permis au joueur dont c'est le tour
static void printLegalMoves(engine::Engine& engine) {
    int player = engine.getCurrentPlayerIndex();
    cout << "Au tour de " << playerName(player) << " - coups possibles :";
    for (auto& move : engine::Rules::getLegalMoves(engine.getState(), player))
        cout << " " << move.first << "(" << ticketName(move.second) << ")";
    cout << endl;
}
// Tant que le joueur courant est bloqué, il passe automatiquement.
// Renvoie un message décrivant ce qui s'est passé (vide si personne n'a passé).
static string autoPass(engine::Engine& engine) {
    string message;
    while (!engine::Rules::isGameOver(engine.getState())) {
        int player = engine.getCurrentPlayerIndex();
        if (!engine::Rules::getLegalMoves(engine.getState(), player).empty())
            break;                                        // il peut jouer : on s'arrête

        unsigned int before = engine.getRecord().size();
        engine.addCommand(make_unique<engine::PassCommand>(player));
        engine.update();
        if (engine.getRecord().size() == before)
            break;                                        // sécurité : pass refusé

        string line = playerName(player) + " cannot move and passes.";
        cout << line << endl;
        message += line + "\n";
    }
    if (engine::Rules::isGameOver(engine.getState()))
        message += "Game over!";
    return message;
}
// Mode "render" : tour 0 avec le moteur, puis on joue en cliquant
static void runRender(unsigned int seed) {
    cout << "Seed utilisé : " << seed << endl;

    engine::Engine engine;
    engine.init();

    // Tour 0 : tirage des cartes Départ et placement de chaque joueur
    int nbPlayers = (int) engine.getState().getPlayers().size();
    vector<int> starts = engine::Rules::drawStartStations(nbPlayers, seed);
    for (int i = 0; i < nbPlayers; i++) {
        engine.addCommand(make_unique<engine::StartCommand>(i, starts[i]));
        engine.update();
        cout << playerName(i) << " commence en " << starts[i] << endl;
    }
    printLegalMoves(engine);                  // coups possibles du premier joueur (Mister X)

    Scene scene(engine.getState());           // l'affichage lit l'état du moteur

    // Quand le joueur choisit un coup dans la fenêtre : on l'envoie au moteur.
    // Renvoie true si le coup est accepté (la Scene affiche alors l'écran « Joueur suivant »)
    scene.onMove = [&engine, &scene](int station, Ticket ticket) -> bool {
        int player = engine.getCurrentPlayerIndex();
        unsigned int before = engine.getRecord().size();

        engine.addCommand(make_unique<engine::MoveCommand>(player, station, ticket));
        engine.update();                      // exécute le coup, puis nextPlayer()

        bool accepted = (engine.getRecord().size() > before);
        if (accepted) {
            cout << playerName(player) << " → " << station << " (" << ticketName(ticket) << ")" << endl;
            scene.statusMessage = autoPass(engine);   // les joueurs bloqués passent tout seuls
        } else {
            cout << "Coup refusé : " << playerName(player) << " ne peut pas aller en "
                 << station << " en " << ticketName(ticket) << endl;
        }

        printLegalMoves(engine);              // coups possibles du joueur suivant
        return accepted;
    };

    scene.runScene();
}
// Mode "board" : l'ancien test du plateau
static void runBoardDemo() {
    Board board;
    for (auto neighbor : board.getNeighbors(77))
        cout << neighbor << endl;
    cout << board.areConnected(77, 79) << endl;
    cout << board.getStation(78).getId() << endl;
    cout << "It works !" << endl;
}

// Mode "engine" : une partie complète, chaque joueur joue un coup légal au hasard
static void runEngineDemo(unsigned int seed) {
    cout << "=== Partie de démonstration (seed = " << seed << ") ===" << endl;

    mt19937 random(seed);
    engine::Engine engine;
    engine.init();
    GameState& game = engine.getState();
    int nbPlayers = (int) game.getPlayers().size();

    // ---- Tour 0 : tirage des cartes Départ, puis une StartCommand par joueur
    vector<int> starts = engine::Rules::drawStartStations(nbPlayers, seed);
    for (int i = 0; i < nbPlayers; i++) {
        engine.addCommand(make_unique<engine::StartCommand>(i, starts[i]));
        engine.update();
        cout << "[Tour 0] " << playerName(i) << " commence en " << starts[i] << endl;
    }

    // ---- Tours 1 à 24
    int safety = 0;                                     // évite une boucle infinie en cas de bug
    while (!engine::Rules::isGameOver(game) && safety < 1000) {
        safety++;
        int p = engine.getCurrentPlayerIndex();
        int turn = game.getTurn();
        unsigned int recordBefore = engine.getRecord().size();

        vector<pair<int, Ticket>> moves = engine::Rules::getLegalMoves(game, p);
        if (moves.empty()) {
            engine.addCommand(make_unique<engine::PassCommand>(p));
            cout << "[Tour " << turn << "] " << playerName(p) << " est bloqué : il passe" << endl;
        } else {
            uniform_int_distribution<int> pick(0, (int) moves.size() - 1);
            pair<int, Ticket> move = moves[pick(random)];
            engine.addCommand(make_unique<engine::MoveCommand>(p, move.first, move.second));
            cout << "[Tour " << turn << "] " << playerName(p) << " va en " << move.first
                 << " (" << ticketName(move.second) << ")" << endl;
        }
        engine.update();

        // Un coup tiré de getLegalMoves doit toujours être accepté : sinon c'est un bug
        if (engine.getRecord().size() == recordBefore) {
            cerr << "ERREUR : le moteur a refusé un coup légal !" << endl;
            break;
        }

        // Tour d'apparition : on affiche où Mister X a été vu
        if (p == 0 && engine::Rules::isRevealTurn(turn)) {
            MrX* mrx = dynamic_cast<MrX*>(game.getPlayers()[0]);
            cout << "   >>> Mister X se montre en " << mrx->getLastKnownStationId() << " !" << endl;
        }
    }

    // ---- Résultat
    cout << endl << "=== Fin de la partie au tour " << game.getTurn() << " ===" << endl;
    engine::Winner winner = engine::Rules::getWinner(game);
    if (winner == engine::DETECTIVES) {
        int d = engine::Rules::getCapturer(game);
        if (d != -1)
            cout << "Les détectives gagnent : " << playerName(d) << " a capturé Mister X !" << endl;
        else
            cout << "Les détectives gagnent : Mister X est bloqué !" << endl;
    } else if (winner == engine::MRX) {
        cout << "Mister X gagne !" << endl;
    } else {
        cout << "Partie interrompue (pas de gagnant)" << endl;
    }

    // ---- Sauvegarde de l'historique
    ofstream file("record.json");
    file << engine.getRecord();
    cout << engine.getRecord().size() << " coups enregistrés dans record.json" << endl;
}

int main(int argc, char* argv[])
{
    string mode = (argc >= 2) ? argv[1] : "render";

    if (mode == "engine") {
        unsigned int seed = (argc >= 3) ? stoul(argv[2]) : random_device{}();
        runEngineDemo(seed);
    } else if (mode == "board") {
        runBoardDemo();
    } else {
        unsigned int seed = (argc >= 3) ? stoul(argv[2]) : random_device{}();
        runRender(seed);
    }
    return 0;
}

// LCOV_EXCL_END