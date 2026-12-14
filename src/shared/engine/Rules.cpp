#include "Rules.h"
#include "state/MrX.h"
#include "state/GameState.h"
#include "state/Transport.h"
#include <algorithm>
#include <array>
#include <random>

namespace {
    constexpr int FIRST_TURN = 0;
    constexpr int LAST_TURN = 24;
    constexpr int NB_BLACK_FOR_DOUBLE_BLACK = 2;
    constexpr std::array<int, 5> REVEAL_TURNS = {3, 8, 13, 18, 24};
    constexpr std::array<int, 31> START_STATIONS = {
        35, 45, 51, 71, 78, 104, 106, 127, 132, 146, 166, 170, 172,
        13, 26, 29, 34, 50, 53, 91, 94, 103, 112, 117, 123, 138, 141,
        155, 174, 197, 198};
    constexpr state::Ticket ALL_TICKETS[] = { state::TaxiTicket, state::BusTicket,
                                      state::TrainTicket, state::BlackTicket };
    std::vector<int> uniqueNeighbors(const state::GameState& game, int station) {
        std::vector<int> neighbors = game.getBoard().getNeighbors(station);
        std::sort(neighbors.begin(), neighbors.end());
        neighbors.erase(std::unique(neighbors.begin(), neighbors.end()), neighbors.end());
        return neighbors;
    }
    bool ticketMatches(const state::Ticket ticket, const state::Transport transport) {
        switch (ticket) {
            case state::TaxiTicket:  return transport == state::Taxi;
            case state::BusTicket:   return transport == state::Bus;
            case state::TrainTicket: return transport == state::Train;
            case state::BlackTicket: return true;   // le Black Ticket permet tout, y compris le bateau
            default:                 return false;
        }
    }

    bool isValidPlayer(const state::GameState& game, int playerId) {
        return playerId >= 0 && playerId < static_cast<int>(game.getPlayers().size());
    }
}
namespace engine{
    MoveError Rules::checkMoveFrom(const state::GameState& game, int playerId, int from,
                               int destination, state::Ticket ticket) {
        if (!isValidPlayer(game, playerId)) {
            return UNKNOWN_PLAYER;
        }

        if (game.getTurn() == FIRST_TURN) {
            return GAME_NOT_STARTED;
        }

        const auto& players = game.getPlayers();
        const state::Player* player = players[playerId];

        const std::vector<state::Transport> transports =
            game.getBoard().getTransportsBetween(from, destination);
        if (transports.empty()) {
            return NOT_CONNECTED;                           // aucune liaison entre les deux stations
        }

        const bool linkOk = std::any_of(transports.begin(), transports.end(),
            [ticket](state::Transport t) { return ticketMatches(ticket, t); });
        if (!linkOk) {
            return WRONG_TICKET;                            // reliées, mais pas avec ce ticket
        }

        if (player->getNbOfTickets(ticket) <= 0) {
            return NO_TICKET_LEFT;
        }

        if (game.getBoard().isStationTaken(destination)) {
            return STATION_OCCUPIED;
        }

        for (int i = MRX_INDEX + 1; i < static_cast<int>(players.size()); i++) {
            if (players[i]->getCurrentStationId() == destination) {
                return STATION_OCCUPIED;
            }
        }
        return MOVE_ALLOWED;
    }

    MoveError Rules::checkMove(const state::GameState& game, int playerId,
                           int destination, state::Ticket ticket) {
        if (!isValidPlayer(game, playerId)) {
            return UNKNOWN_PLAYER;
        }
        const int from = game.getPlayers()[playerId]->getCurrentStationId();
        return checkMoveFrom(game, playerId, from, destination, ticket);
    }

    // Le coup « joueur playerId va en destination avec ce ticket » est-il permis ?
    bool Rules::isLegalMove(const state::GameState& game, int playerId,
                            int destination, state::Ticket ticket) {
        return checkMove(game, playerId, destination, ticket) == MOVE_ALLOWED;
    }

    // Tous les coups possibles d'un joueur : liste de (destination, ticket)
    std::vector<std::pair<int, state::Ticket>> Rules::getLegalMoves(const state::GameState& game, int playerId) {
        std::vector<std::pair<int, state::Ticket>> moves;
        const auto& players = game.getPlayers();
        if (!isValidPlayer(game, playerId)) {
            return moves;                                   // joueur inexistant : aucun coup
        }

        const int from = players[playerId]->getCurrentStationId();
        if (from <= 0) {
            return moves;                                   // pas encore placé (tour 0)
        }

        // Les voisins sans doublons (deux stations peuvent être reliées par taxi ET bus)
        for (int station : uniqueNeighbors(game, from)) {
            for (state::Ticket t : ALL_TICKETS) {
                if (isLegalMove(game, playerId, station, t)) {
                    moves.emplace_back(station, t);
                }
            }
        }
        return moves;
    }

    // Tous les coups doubles possibles de Mister X : (dest1, ticket1, dest2, ticket2)
    std::vector<std::tuple<int, state::Ticket, int, state::Ticket>> Rules::getLegalDoubleMoves(
        const state::GameState& game, int playerId) {
        std::vector<std::tuple<int, state::Ticket, int, state::Ticket>> doubles;
        const auto& players = game.getPlayers();
        if (!isValidPlayer(game, playerId)) {
            return doubles;
        }
        const auto* mrx = dynamic_cast<const state::MrX*>(players[playerId]);
        if (mrx == nullptr || !mrx->hasDoubleTicket()) {
            return doubles;                                 // détective ou plus de ticket double
        }

        for (const auto& first : getLegalMoves(game, playerId)) {
            for (int n : uniqueNeighbors(game, first.first)) {
                for (state::Ticket t : ALL_TICKETS) {
                    if (isLegalDoubleMove(game, playerId, first.first, first.second, n, t)) {
                        doubles.emplace_back(first.first, first.second, n, t);
                    }
                }
            }
        }
        return doubles;
        }

    // Mister X se montre-t-il à la fin de ce tour ?
    bool Rules::isRevealTurn(int turn) {
        return std::find(REVEAL_TURNS.begin(), REVEAL_TURNS.end(), turn) != REVEAL_TURNS.end();
    }

    // La partie est-elle terminée ?
    bool Rules::isGameOver(const state::GameState& game) {
        const auto& players = game.getPlayers();
        if (players.empty())
            return true;                                    // LCOV_EXCL_LINE : GameState a toujours des joueurs
        if (game.getTurn() == FIRST_TURN) {
            return false;                                   // tour 0 : placement, pas encore commencé
        }
        if (getCapturer(game) != NO_CAPTURER) {
            return true;
        }

        if (game.getTurn() > LAST_TURN) {
            return true;
        }

        const bool mrxToPlay = (game.getCurrentPlayer() == players[MRX_INDEX]);
        const bool mrxCantMove = getLegalMoves(game, MRX_INDEX).empty();
        if (mrxToPlay && mrxCantMove)
            return true;

        // Plus aucun détective ne peut bouger
        for (int i = MRX_INDEX + 1; i < static_cast<int>(players.size()); i++) {
            if (!getLegalMoves(game, i).empty())
                return false;
        }
        return true;
    }

    // Pourquoi le Coup double de Mister X est-il permis ou non ?
    MoveError Rules::checkDoubleMove(const state::GameState& game, int playerId,
        int firstDestination, state::Ticket firstTicket,
            int secondDestination, state::Ticket secondTicket) {
        const auto& players = game.getPlayers();
        if (!isValidPlayer(game, playerId)) {
            return UNKNOWN_PLAYER;
        }

        // Pas de Coup double au dernier tour
        if (game.getTurn() >= LAST_TURN) {
            return DOUBLE_ON_LAST_TURN;
        }

        const auto* mrx = dynamic_cast<const state::MrX*>(players[playerId]);
        if (mrx == nullptr) {
            return NOT_MRX;
        }
        if (!mrx->hasDoubleTicket()) {
            return NO_DOUBLE_TICKET;
        }

        const bool mrXUsesTwoBlackTickets = (firstTicket == state::BlackTicket &&
                                             secondTicket == state::BlackTicket);
        if (mrXUsesTwoBlackTickets &&
            mrx->getNbOfTickets(state::BlackTicket) < NB_BLACK_FOR_DOUBLE_BLACK) {
            return NOT_ENOUGH_BLACK;
            }

        const MoveError first = checkMove(game, playerId, firstDestination, firstTicket);
        if (first != MOVE_ALLOWED) {
            return first;
        }

        // 2e déplacement calculé depuis l'arrivée du 1er, sans toucher à l'état
        return checkMoveFrom(game, playerId, firstDestination, secondDestination, secondTicket);
    }
    // Le Coup double de Mister X est-il permis ?
    bool Rules::isLegalDoubleMove(const state::GameState& game, int playerId,
                                  int firstDestination, state::Ticket firstTicket,
                                  int secondDestination, state::Ticket secondTicket) {
        return checkDoubleMove(game, playerId, firstDestination, firstTicket,
                               secondDestination, secondTicket) == MOVE_ALLOWED;
    }

    bool Rules::isLegalPass(const state::GameState& game, int playerId) {
        if (!isValidPlayer(game, playerId)) {
            return false;                       // joueur inconnu
        }
        if (game.getTurn() == FIRST_TURN) {
            return false;                       // phase de placement
        }
        if (playerId == MRX_INDEX) {
            return false;                       // Mister X ne peut pas passer
        }

        // On ne peut passer que s'il n'existe aucun coup légal
        return getLegalMoves(game, playerId).empty();
    }

    // Le joueur peut-il commencer la partie sur cette station ?
    bool Rules::isLegalStart(const state::GameState& game, int playerId, int station) {
        const auto& players = game.getPlayers();

        if (game.getTurn() != FIRST_TURN) {
            return false;
        }
        if (!isValidPlayer(game, playerId))
            return false;                                   // joueur inexistant

        const bool found = std::find(START_STATIONS.begin(), START_STATIONS.end(), station)
                     != START_STATIONS.end();
        if (!found)
            return false;                                   // pas une carte Départ

        for (int i = MRX_INDEX; i < static_cast<int>(players.size()); i++) {
            if (i != playerId && players[i]->getCurrentStationId() == station)
                return false;                               // déjà prise
        }
        return true;
    }

        // Numéro du détective qui est sur la case de Mr X (1 à 4), ou NO_CAPTURER
    int Rules::getCapturer(const state::GameState& game)  {
        const auto& players = game.getPlayers();
        if (players.empty())
            return NO_CAPTURER;                                      // LCOV_EXCL_LINE : GameState a toujours des joueurs

        const int mrxStation = players[MRX_INDEX]->getCurrentStationId();
        if (mrxStation == NO_STATION) {
            return NO_CAPTURER;
        }

        for (int i = MRX_INDEX + 1; i < static_cast<int>(players.size()); i++) {
            if (players[i]->getCurrentStationId() == mrxStation)
                return i;
        }
        return NO_CAPTURER;
    }

    // Qui a gagné ? NONE tant que la partie continue
    Winner Rules::getWinner(const state::GameState& game) {
        if (!isGameOver(game))
            return NONE;                                   // la partie continue

        const auto& players = game.getPlayers();
        if (players.empty())
            return NONE;                                    // LCOV_EXCL_LINE : GameState a toujours des joueurs

        if (getCapturer(game) != NO_CAPTURER)
            return DETECTIVES;                             // Mr X est capturé

        if (game.getTurn() > LAST_TURN)
            return MRX;                                    // il a tenu jusqu'au bout

        if (game.getCurrentPlayer() == players[MRX_INDEX] && getLegalMoves(game, MRX_INDEX).empty())
            return DETECTIVES;                             // Mr X est bloqué

        return MRX;                                        // tous les détectives sont bloqués
    }
    // La liste des cartes Départ
    std::vector<int> Rules::getStartStations() {
        return std::vector<int>(START_STATIONS.begin(), START_STATIONS.end());
    }

    // On mélange le paquet, puis chaque joueur prend la carte suivante
    std::vector<int> Rules::drawStartStations(int nbPlayers, unsigned int seed) {
        std::vector<int> deck(START_STATIONS.begin(), START_STATIONS.end());
        std::mt19937 generator(seed);
        std::shuffle(deck.begin(), deck.end(), generator);
        const int count = std::clamp(nbPlayers, 0, static_cast<int>(deck.size()));
        deck.resize(static_cast<std::size_t>(count));
        return deck;
    }
}
