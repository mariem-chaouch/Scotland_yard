#include "Engine.h"

#include <filesystem>
#include <fstream>
#include <iostream>

#include "DoubleMoveCommand.h"
#include "MoveCommand.h"
#include "PassCommand.h"
#include "StartCommand.h"
#include "state/MrX.h"
#include "engine/Rules.h"

namespace engine {
    namespace {
        class StateNotificationBatch {
        public:
            explicit StateNotificationBatch(state::GameState& state): gameState(state) {
                gameState.beginNotificationBatch();
            }
            StateNotificationBatch(const StateNotificationBatch&) = delete;
            StateNotificationBatch& operator=(const StateNotificationBatch&) = delete;

            ~StateNotificationBatch() {
                gameState.endNotificationBatch(committed);
            }

            void commit() {
                gameState.notifyStateChanged();
                committed = true;
            }

        private:
            state::GameState& gameState;
            bool committed = false;
        };

    // Lit le fichier ; false s'il est absent, mal formé ou vide
    bool readRecord(const std::string& path, Json::Value& loaded) {
        std::ifstream file(path);
        std::string errors;
        return file
            && Json::parseFromStream(Json::CharReaderBuilder(), file, &loaded, &errors)
            && loaded.isArray() && !loaded.empty();
    }

    state::Ticket readTicket(const Json::Value& move) {
        return static_cast<state::Ticket>(move["ticket"].asInt());
    }

    // Recrée la commande d'une entrée ; nullptr si le type est inconnu
    std::unique_ptr<Command> makeCommand(const Json::Value& entry) {
        const int player = entry["player"].asInt();
        switch (entry["type"].asInt()) {
            case START:
                return std::make_unique<StartCommand>(player, entry["station"].asInt());
            case MOVE:
                return std::make_unique<MoveCommand>(
                    player, entry["destination"].asInt(), readTicket(entry));
            case DOUBLE_MOVE:
                return std::make_unique<DoubleMoveCommand>(player,
                    entry["first"]["destination"].asInt(), readTicket(entry["first"]),
                    entry["second"]["destination"].asInt(), readTicket(entry["second"]));
            case PASS:
                return std::make_unique<PassCommand>(player);
            default:
                return nullptr;
        }
    }

    // Rejoue les entrées dans l'ordre ; false dès qu'une commande est invalide ou refusée
    bool replay(Engine& engine, const Json::Value& entries) {
        for (const Json::Value& entry : entries) {
            auto command = makeCommand(entry);
            if (!command) {
                return false;
            }
            const auto before = engine.getRecord().size();
            engine.addCommand(std::move(command));
            engine.update();
            if (engine.getRecord().size() == before) {
                return false;
            }
        }
        return true;
    }
    }

    // Constructeur : l'historique commence comme un tableau JSON vide
    Engine::Engine() : record(Json::arrayValue) {}

    Engine::~Engine() = default;

    state::GameState& Engine::getState() {
        return currentState;
    }


    // tour 0 : placement
    void Engine::init() {
        commands.clear();                              // aucune commande en attente
        record = Json::Value(Json::arrayValue);        // historique vide

        const auto& players = currentState.getPlayers();
        if (players.empty()) {
            return;                                    // LCOV_EXCL_LINE
        }

        // On libère les stations occupées AVANT que reset() ne remette les joueurs à 0
        for (state::Player* player : players) {
            if (player->getCurrentStationId() != Rules::NO_STATION) {
                currentState.setStationTaken(player->getCurrentStationId(), false);
            }
        }

        currentState.reset();
        currentState.setTurn(0);                       // tour 0 : placement
        currentState.setCurrentPlayer(players[Rules::MRX_INDEX]);     // Mister X se place en premier
    }

    // Range une commande dans la file d'attente (elle n'est pas encore exécutée)
    void Engine::addCommand(std::unique_ptr<Command> ptr_cmd) {
        commands.push_back(std::move(ptr_cmd));
    }
    
    // Renvoie l'historique des coups joués, au format JSON
    const Json::Value &Engine::getRecord() const{
        return record;
    }

    // Position (0, 1, 2…) du joueur dont c'est le tour dans la liste des joueurs
    int Engine::getCurrentPlayerIndex() const {
        const auto& players = currentState.getPlayers();
        for (int i = Rules::MRX_INDEX; i < static_cast<int>(players.size()); i++) {
            if (players[i] == currentState.getCurrentPlayer()) {
                return i;
            }
        }
        return 0;    // par défaut : Mister X
    }

    // Passe la main au joueur suivant, et au tour suivant si tout le monde a joué
    void Engine::nextPlayer() {
        const auto& players = currentState.getPlayers();
        if (players.empty()) {
            return;
        }

        const int index = getCurrentPlayerIndex();
        if (index + 1 < static_cast<int>(players.size())) {
            currentState.setCurrentPlayer(players[index + 1]);          // joueur suivant
        } else {
            currentState.setTurn(currentState.getTurn() + 1);           // nouveau tour
            currentState.setCurrentPlayer(players[Rules::MRX_INDEX]);                  // Mister X recommence
        }
    }

    
    // Exécute les commandes en attente, dans l'ordre d'arrivée
    void Engine::update() {
        for (auto& cmd : commands) {
            if (Rules::isGameOver(currentState)) {
                break;                                  // partie terminée : on ne joue plus
            }
            if (cmd->getPlayerId() != getCurrentPlayerIndex()) {
                continue;                               // pas son tour : commande ignorée
            }
            const int turn = currentState.getTurn();          // tour AVANT execute (un Coup double l'avance)
            StateNotificationBatch notificationBatch(currentState);
            if (cmd->execute(this)) {
                Json::Value entry = cmd->serialize();
                entry["turn"] = turn;
                record.append(entry);
                nextPlayer();

                // Fin du tour (la main revient à Mister X) ou fin de partie
                const bool roundOver = getCurrentPlayerIndex() == Rules::MRX_INDEX;
                if (!recordPath.empty() && (roundOver || Rules::isGameOver(currentState))) {
                    saveRecord(recordPath);
                }
                notificationBatch.commit();
            }
        }
        commands.clear();                               // la file est vidée APRÈS la boucle
    }

    // Un joueur vient d'aller de "from" à "to" : on met à jour l'occupation des stations
    void Engine::updateTaken(int from, int to) {
        if (from != Rules::NO_STATION) {
            currentState.setStationTaken(from, false);   // l'ancienne station est libérée
        }
        currentState.setStationTaken(to, true);      // la nouvelle est occupée
    }

    // Écrit l'historique dans un fichier JSON ; false si l'écriture échoue
    bool Engine::saveRecord(const std::string& path) const {
        std::cout << "Sauvegarde de " << record.size() << " coups dans "<< std::filesystem::absolute(path) << std::endl;
        std::ofstream file(path);
        if (!file) {
            return false;
        }
        file << record;
        file.close();
        return !file.fail();
    }

    void Engine::setRecordPath(const std::string &path) {
        recordPath = path;
    }


    std::string Engine::describe(MoveError error)
    {
        switch (error)
        {
            case GAME_NOT_STARTED:    return "The game has not started";
            case UNKNOWN_PLAYER:      return "Unknown player";
            case NOT_CONNECTED:       return "These stations are not connected";
            case WRONG_TICKET:        return "No link between them with this ticket";
            case NO_TICKET_LEFT:      return "No ticket left for this transport";
            case STATION_OCCUPIED:    return "Station occupied by a detective";
            case NO_DOUBLE_TICKET:    return "No double ticket left";
            case DOUBLE_ON_LAST_TURN: return "No double move on the last turn";
            case NOT_ENOUGH_BLACK:    return "Two black moves need 2 black tickets";
            case NOT_MRX:             return "Only Mister X can double move";
            default:                          return "Unknown move error";
        }
    }

    // Rejoue une partie enregistrée ; false si le fichier est absent ou invalide
    bool Engine::loadRecord(const std::string& path) {
        Json::Value loaded;
        if (!readRecord(path, loaded)) {
            return false;                    // la partie en cours n'est pas touchée
        }

        const std::string savedPath = recordPath;
        recordPath.clear();                  // pas de sauvegarde pendant qu'on rejoue
        init();

        bool valid = false;
        try {
            valid = replay(*this, loaded);
        } catch (const Json::Exception&) {
            // champ du mauvais type : le fichier est invalide
        }

        recordPath = savedPath;
        if (!valid) {
            init();
        }
        return valid;
    }
}