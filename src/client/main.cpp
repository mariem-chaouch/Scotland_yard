#include <iostream>
#include <fstream>
#include <random>
#include <memory>
#include <string>
#include "render.h"
#include "ai/RandomAI.h"
// The following lines are here to check that SFML is installed and working
#include <SFML/Graphics.hpp>

#include "ai/AIFactory.h"
#include "ai/PathFinder.h"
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

static Controllers makeControllers(const std::vector<ai::AILevel>& levels,
                                   const state::GameState& game, unsigned int seed) {
    Controllers ctrl;
    for (int i = 0; i < static_cast<int>(levels.size()); i++)
               ctrl.push_back(ai::AIFactory::create(levels[i], game, seed + i, i));      // nullptr si HUMAN
    return ctrl;
}

static std::vector<ai::AILevel> uniformLevels(ai::AILevel level) {
    engine::Engine e;
    e.init();
    return std::vector<ai::AILevel>(e.getState().getPlayers().size(), level);
}

// Fait jouer l'IA du joueur courant. false si c'est un humain, ou si le coup est refusé.
static bool playAITurn(engine::Engine& engine, Controllers& ctrl, bool verbose = false) {
    const int p = engine.getCurrentPlayerIndex();
    if (p >= (int) ctrl.size() || !ctrl[p])
        return false;

    auto command = ctrl[p]->run(engine, p);

    // On décrit le coup avant de le confier au moteur
    std::string line;
    if (verbose) {
        const std::string name = engine.getState().getPlayers()[p]->getDisplayName();
        if (auto* move = dynamic_cast<engine::MoveCommand*>(command.get()))
            line = name + " -> " + std::to_string(move->getDestination());
        else if (dynamic_cast<engine::DoubleMoveCommand*>(command.get()))
            line = name + " plays a double move";
        else if (dynamic_cast<engine::PassCommand*>(command.get()))
            line = name + " cannot move and passes.";
    }

    const auto before = engine.getRecord().size();
    engine.addCommand(std::move(command));
    engine.update();
    const bool accepted = engine.getRecord().size() > before;   // refus => false, pas de boucle infinie

    if (accepted && !line.empty())
        std::cout << line << std::endl;
    return accepted;
}

// Nom lisible d'un joueur : 0 = Mister X, puis les détectives
static string playerName(int i) {
    return (i == 0) ? "Mister X" : "Detective " + to_string(i);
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

static engine::Winner playAIGame(const std::vector<ai::AILevel>& levels, unsigned int seed) {
    engine::Engine engine;                       // Engine neuf à chaque partie
    engine.init();
    state::GameState& game = engine.getState();
    const int nb = (int) game.getPlayers().size();

    std::vector<int> starts = engine::Rules::drawStartStations(nb, seed);
    for (int i = 0; i < nb; i++) {
        engine.addCommand(std::make_unique<engine::StartCommand>(i, starts[i]));
        engine.update();
    }

    Controllers ctrl = makeControllers(levels, game, seed);
    while (!engine::Rules::isGameOver(game) && playAITurn(engine, ctrl)) {}
    return engine::Rules::getWinner(game);
}

static void runAIBatch(int nbGames, const std::vector<ai::AILevel>& levels, unsigned int seed) {
    int mrx = 0, det = 0, none = 0;
    for (int g = 0; g < nbGames; g++) {
        switch (playAIGame(levels,seed + g * 100)) {
            case engine::MRX:        mrx++; break;
            case engine::DETECTIVES: det++; break;
            default:                 none++; break;
        }
    }
    std::cout << nbGames << " parties : Mister X " << mrx
              << ", détectives " << det << ", interrompues " << none << std::endl;
}
// Mode "pathfinder" : test de l'algorithme BFS
static void runPathFinderDemo()
{
    Board board;
    ai::PathFinder pathFinder(board);

    cout << "=== PathFinder Demo ===" << endl;

    // Test 1 : distance vers la même station
    cout << "\n[Test 1] Same station" << endl;
    cout << "77 -> 77 : "
         << pathFinder.getDistance(77, 77) << endl;

    // Test 2 : distance vers les voisins directs
    cout << "\n[Test 2] Direct neighbors" << endl;

    for (int neighbor : board.getNeighbors(77))
    {
        cout << "77 -> " << neighbor << " : "
             << pathFinder.getDistance(77, neighbor)
             << endl;
    }

    // Test 3 : distance entre deux stations éloignées
    cout << "\n[Test 3] Distant stations" << endl;

    cout << "1 -> 100 : "
         << pathFinder.getDistance(1, 100) << endl;

    cout << "100 -> 1 : "
         << pathFinder.getDistance(100, 1) << endl;

    // Test 4 : destination inexistante
    cout << "\n[Test 4] Invalid destination" << endl;

    cout << "1 -> -1 : "
         << pathFinder.getDistance(1, -1) << endl;

    // Test 5 : BFS complet
    cout << "\n[Test 5] All distances from station 77" << endl;

    auto distances = pathFinder.getDistances(77);

    cout << "Reachable stations: "
         << distances.size() << endl;

    for (const auto& [station, distance] : distances)
    {
        cout << "Station " << station
             << " : distance = " << distance << endl;
    }

    cout << "\n=== End of PathFinder Demo ===" << endl;
    // Test 6 : Shortest path
    cout << "\n[Test 6] Shortest path from 1 to 100" << endl;

    auto path = pathFinder.getShortestPath(1, 100);

    for (size_t i = 0; i < path.size(); ++i)
    {
        cout << path[i];

        if (i + 1 < path.size())
        {
            cout << " -> ";
        }
    }

    cout << endl;

    if (!path.empty())
    {
        cout << "Path length: " << path.size() - 1 << endl;
    }

    cout << "BFS distance: "
         << pathFinder.getDistance(1, 100) << endl;


    // Test 7 : Same station
    cout << "\n[Test 7] Shortest path to same station" << endl;

    auto samePath = pathFinder.getShortestPath(77, 77);

    for (int station : samePath)
    {
        cout << station << " ";
    }

    cout << endl;


    // Test 8 : Invalid destination
    cout << "\n[Test 8] Shortest path to invalid destination" << endl;

    auto invalidPath = pathFinder.getShortestPath(1, -1);

    cout << "Path is empty: "
         << boolalpha << invalidPath.empty() << endl;


    // Test 9 : Validate path connections
    cout << "\n[Test 9] Validate path connections" << endl;

    bool valid = !path.empty()
                 && path.front() == 1
                 && path.back() == 100;

    for (size_t i = 1; i < path.size(); ++i)
    {
        if (!board.areConnected(path[i - 1], path[i]))
        {
            valid = false;
            break;
        }
    }

    cout << "Valid path: " << boolalpha << valid << endl;
}


// Mode "render" : tour 0 avec le moteur, puis affichage
static void runRender(unsigned int seed) {
    cout << "Seed utilisé : " << seed << endl;

    engine::Engine engine;
    engine.init();
    engine.setRecordPath("record.json");

    int nbPlayers = (int) engine.getState().getPlayers().size();
    vector<int> starts = engine::Rules::drawStartStations(nbPlayers, seed);
    for (int i = 0; i < nbPlayers; i++) {
        engine.addCommand(make_unique<engine::StartCommand>(i, starts[i]));
        engine.update();
        cout << playerName(i) << " commence en " << starts[i] << endl;
    }

    Controllers ctrl(nbPlayers);   // humains tant que le menu n'est pas validé

    Scene scene(engine);
    scene.aiTurn = [&]() { return playAITurn(engine, ctrl, true); };
    scene.configureAI = [&](const std::vector<ai::AILevel>& levels) {
        ctrl = makeControllers(levels, engine.getState(), std::random_device{}());
    };
    scene.runBatch = [&](const std::vector<ai::AILevel>& levels) {
        runAIBatch(100, levels, seed);
    };
    scene.runScene();

    if (!engine.saveRecord("record.json")) {
        cerr << "ERREUR : impossible d'écrire record.json" << endl;
    }
}

int main(int argc, char* argv[])
{
    string mode = (argc >= 2) ? argv[1] : "render";

    if (mode == "engine") {
        unsigned int seed = (argc >= 3)
            ? stoul(argv[2]) : random_device{}();

        runEngineDemo(seed);

    } else if (mode == "board") {

        runBoardDemo();

    } else if (mode == "pathfinder") {

        runPathFinderDemo();

    } else if (mode == "ai") {

        runAIBatch(argc >= 3 ? stoi(argv[2]) : 100, uniformLevels(ai::RANDOM), 42);
    } else {

        unsigned int seed = (argc >= 3)
            ? stoul(argv[2]) : random_device{}();

        runRender(seed);
    }

    return 0;
}

// LCOV_EXCL_END