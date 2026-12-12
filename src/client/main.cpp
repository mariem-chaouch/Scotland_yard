#include <iostream>
#include <fstream>
#include <random>
#include <memory>
#include <string>
#include "render.h"
#include "ai/RandomAI.h"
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

using Controllers = std::vector<std::unique_ptr<ai::AI>>;   // nullptr = humain

// Fait jouer l'IA du joueur courant. false si c'est un humain, ou si le coup est refusé.
static bool playAITurn(engine::Engine& engine, Controllers& ctrl) {
    const int p = engine.getCurrentPlayerIndex();
    if (p >= (int) ctrl.size() || !ctrl[p])
        return false;
    const auto before = engine.getRecord().size();
    engine.addCommand(ctrl[p]->run(engine, p));
    engine.update();
    return engine.getRecord().size() > before;   // refus => false, pas de boucle infinie
}

// Nom lisible d'un joueur : 0 = Mister X, puis les détectives
static string playerName(int i) {
    return (i == 0) ? "Mister X" : "Detective " + to_string(i);
}
// Mode "render" : la fenêtre graphique (travail d'Adam)
// Mode "render" : tour 0 avec le moteur, puis affichage
static void runRender(unsigned int seed) {
    cout << "Seed utilisé : " << seed << endl;

    engine::Engine engine;
    engine.init();

    int nbPlayers = (int) engine.getState().getPlayers().size();
    vector<int> starts = engine::Rules::drawStartStations(nbPlayers, seed);
    for (int i = 0; i < nbPlayers; i++) {
        engine.addCommand(make_unique<engine::StartCommand>(i, starts[i]));
        engine.update();
        cout << playerName(i) << " commence en " << starts[i] << endl;
    }

    Controllers ctrl(nbPlayers);                 // tout à nullptr = humains
    ctrl[0] = std::make_unique<ai::RandomAI>(engine.getState(), seed);   // Mister X = IA

    Scene scene(engine);
    scene.aiTurn = [&]() { return playAITurn(engine, ctrl); };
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

static engine::Winner playAIGame(unsigned int seed) {
    engine::Engine engine;                       // Engine neuf à chaque partie
    engine.init();
    state::GameState& game = engine.getState();
    const int nb = (int) game.getPlayers().size();

    std::vector<int> starts = engine::Rules::drawStartStations(nb, seed);
    for (int i = 0; i < nb; i++) {
        engine.addCommand(std::make_unique<engine::StartCommand>(i, starts[i]));
        engine.update();
    }

    Controllers ctrl;
    for (int i = 0; i < nb; i++)
        ctrl.push_back(std::make_unique<ai::RandomAI>(game, seed + i));

    while (!engine::Rules::isGameOver(game) && playAITurn(engine, ctrl)) {}
    return engine::Rules::getWinner(game);
}

static void runAIBatch(int nbGames, unsigned int seed) {
    int mrx = 0, det = 0, none = 0;
    for (int g = 0; g < nbGames; g++) {
        switch (playAIGame(seed + g * 100)) {
            case engine::MRX:        mrx++; break;
            case engine::DETECTIVES: det++; break;
            default:                 none++; break;
        }
    }
    std::cout << nbGames << " parties : Mister X " << mrx
              << ", détectives " << det << ", interrompues " << none << std::endl;
}

int main(int argc, char* argv[])
{
    string mode = (argc >= 2) ? argv[1] : "render";

    if (mode == "engine") {
        unsigned int seed = (argc >= 3) ? stoul(argv[2]) : random_device{}();
        runEngineDemo(seed);
    } else if (mode == "board") {
        runBoardDemo();
    } else if (mode == "ai") {
        runAIBatch(argc >= 3 ? stoi(argv[2]) : 1000, 42);
    } else {
        unsigned int seed = (argc >= 3) ? stoul(argv[2]) : random_device{}();
        runRender(seed);
    }
    return 0;
}

// LCOV_EXCL_END