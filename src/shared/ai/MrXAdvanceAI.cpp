#include "MrXAdvancedAI.h"

#include <algorithm>
#include <limits>
#include <random>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "engine/DoubleMoveCommand.h"
#include "engine/MoveCommand.h"
#include "engine/Rules.h"
#include "state/Detective.h"
#include "state/GameState.h"
#include "state/MrX.h"
#include "state/Transport.h"

namespace ai {
namespace {

struct MoveLeg {
    int destination;
    state::Ticket ticket;
};

struct DetectiveThreats {
    std::unordered_map<int, int> reachableBy;

    int countAt(int station) const {
        const auto found = reachableBy.find(station);
        return found == reachableBy.end() ? 0 : found->second;
    }
};

struct Mobility {
    int exits = 0;
    int safeExits = 0;
    int threatenedExits = 0;
};

DetectiveThreats findDetectiveThreats(const state::GameState& game) {
    DetectiveThreats threats;
    const auto& players = game.getPlayers();
    for (std::size_t player = 0; player < players.size(); ++player) {
        if (dynamic_cast<const state::Detective*>(players[player]) == nullptr) {
            continue;
        }
        // Rules applies each detective's actual position, occupancy and ticket stock.
        std::unordered_set<int> destinations;
        for (const auto& move : engine::Rules::getLegalMoves(game,
                                                              static_cast<int>(player))) {
            destinations.insert(move.first);
        }
        for (int destination : destinations) {
            ++threats.reachableBy[destination];
        }
    }
    return threats;
}

double distanceSafety(const PathFinder& pathFinder,
                      const state::GameState& game,
                      int station) {
    std::vector<int> distances;
    const auto& players = game.getPlayers();
    for (const state::Player* player : players) {
        if (dynamic_cast<const state::Detective*>(player) == nullptr) {
            continue;
        }
        const int distance = pathFinder.getDistance(
            station, player->getCurrentStationId());
        if (distance >= 0) {
            distances.push_back(distance);
        }
    }
    if (distances.empty()) {
        return 0.0;
    }

    std::sort(distances.begin(), distances.end());
    double score = 9.0 * distances.front();
    if (distances.size() > 1) {
        score += 3.0 * distances[1];
    }
    for (int distance : distances) {
        score += 0.65 * distance;
    }
    return score;
}

int nearestDetectiveDistance(const PathFinder& pathFinder,
                             const state::GameState& game,
                             int station) {
    int nearest = std::numeric_limits<int>::max();
    for (const state::Player* player : game.getPlayers()) {
        if (dynamic_cast<const state::Detective*>(player) == nullptr) {
            continue;
        }
        const int distance = pathFinder.getDistance(
            station, player->getCurrentStationId());
        if (distance >= 0) {
            nearest = std::min(nearest, distance);
        }
    }
    return nearest == std::numeric_limits<int>::max() ? 0 : nearest;
}

bool detectiveOccupies(const state::GameState& game, int station) {
    for (const state::Player* player : game.getPlayers()) {
        if (dynamic_cast<const state::Detective*>(player) != nullptr &&
            player->getCurrentStationId() == station) {
            return true;
        }
    }
    return false;
}

Mobility evaluateMobility(const state::GameState& game,
                          const state::MrX& mrX,
                          const DetectiveThreats& threats,
                          int station,
                          int blackTicketsRemaining) {
    Mobility mobility;
    const state::Board& board = game.getBoard();
    std::unordered_set<int> uniqueExits;

    // Rules can only inspect a player's station in GameState, so for this
    // hypothetical Mr X station count distinct exits using the same board,
    // occupancy and ticket facts without changing or copying the game state.
    for (int neighbor : board.getNeighbors(station)) {
        if (board.isStationTaken(neighbor) || detectiveOccupies(game, neighbor)) {
            continue;
        }

        bool canMove = false;
        for (state::Transport transport : board.getTransportsBetween(station, neighbor)) {
            if ((transport == state::Taxi && mrX.getNbOfTickets(state::TaxiTicket) > 0) ||
                (transport == state::Bus && mrX.getNbOfTickets(state::BusTicket) > 0) ||
                (transport == state::Train && mrX.getNbOfTickets(state::TrainTicket) > 0) ||
                blackTicketsRemaining > 0) {
                canMove = true;
                break;
            }
        }
        if (canMove) {
            uniqueExits.insert(neighbor);
        }
    }

    mobility.exits = static_cast<int>(uniqueExits.size());
    for (int exit : uniqueExits) {
        if (threats.countAt(exit) == 0) {
            ++mobility.safeExits;
        } else {
            ++mobility.threatenedExits;
        }
    }
    return mobility;
}

int blackTicketCost(int blackTicketsRemaining) {
    // Mr X has five black tickets; the last one is especially valuable.
    return blackTicketsRemaining <= 1 ? 8 : 4;
}

int doubleTicketCost(const state::MrX& mrX) {
    return mrX.getNbDoubleTicket() <= 1 ? 11 : 7;
}

bool readMoveLeg(const Json::Value& move, MoveLeg& leg) {
    if (!move.isObject() || !move["destination"].isInt() || !move["ticket"].isInt()) {
        return false;
    }
    const int ticket = move["ticket"].asInt();
    if (ticket < state::TaxiTicket || ticket > state::BlackTicket) {
        return false;
    }
    leg.destination = move["destination"].asInt();
    leg.ticket = static_cast<state::Ticket>(ticket);
    return true;
}

std::vector<MoveLeg> commandLegs(const engine::Command& command) {
    std::vector<MoveLeg> legs;
    if (const auto* move = dynamic_cast<const engine::MoveCommand*>(&command)) {
        legs.push_back({move->getDestination(), move->getTicket()});
    } else if (dynamic_cast<const engine::DoubleMoveCommand*>(&command) != nullptr) {
        const Json::Value serialized = command.serialize();
        MoveLeg first{};
        MoveLeg second{};
        if (readMoveLeg(serialized["first"], first) &&
            readMoveLeg(serialized["second"], second)) {
            legs.push_back(first);
            legs.push_back(second);
        }
    }
    return legs;
}

int recentVisitCount(const state::MrX& mrX, int station) {
    const auto history = mrX.getHistory();
    const std::size_t count = std::min<std::size_t>(history.size(), 5);
    int visits = 0;
    for (std::size_t i = history.size() - count; i < history.size(); ++i) {
        if (history[i].first == station) {
            ++visits;
        }
    }
    return visits;
}

double legScore(const PathFinder& pathFinder,
                const state::GameState& game,
                const DetectiveThreats& threats,
                const state::MrX& mrX,
                const MoveLeg& leg,
                double weight,
                int blackTicketsRemaining,
                int moveTurn,
                double threatWeight) {
    double score = weight * distanceSafety(pathFinder, game, leg.destination);
    score -= threatWeight * threats.countAt(leg.destination);
    if (leg.ticket == state::BlackTicket) {
        score -= blackTicketCost(blackTicketsRemaining);
        // A black ticket hides the transport choice in the visible history.
        // Value that uncertainty when a detective is close and this move does
        // not reveal Mr X's station; it does not conceal reveal-turn locations.
        if (!engine::Rules::isRevealTurn(moveTurn) &&
            nearestDetectiveDistance(pathFinder, game, leg.destination) <= 2) {
            score += 5.0;
        }
    }
    score -= 1.5 * recentVisitCount(mrX, leg.destination);
    return score;
}

} // namespace

MrXAdvancedAI::MrXAdvancedAI(const state::GameState& gameState)
    : AdvancedAI(gameState) {}

std::unique_ptr<engine::Command> MrXAdvancedAI::run(engine::Engine&, int player) {
    std::vector<std::unique_ptr<engine::Command>> commands;
    listCommands(commands, player);
    if (commands.empty() || player < 0 ||
        player >= static_cast<int>(state.getPlayers().size())) {
        return nullptr;
    }

    const auto* mrX = dynamic_cast<const state::MrX*>(state.getPlayers()[player]);
    if (mrX == nullptr) {
        return nullptr;
    }

    const DetectiveThreats threats = findDetectiveThreats(state);
    std::vector<double> scores(commands.size(), -std::numeric_limits<double>::infinity());
    double bestScore = -std::numeric_limits<double>::infinity();

    for (std::size_t i = 0; i < commands.size(); ++i) {
        const std::vector<MoveLeg> legs = commandLegs(*commands[i]);
        if (legs.empty()) {
            continue;
        }

        int blackTicketsRemaining = mrX->getNbOfTickets(state::BlackTicket);
        double score = 0.0;
        if (legs.size() == 1) {
            score += legScore(pathFinder, state, threats, *mrX, legs[0], 1.0,
                              blackTicketsRemaining, state.getTurn(), 22.0);
            if (legs[0].ticket == state::BlackTicket) {
                --blackTicketsRemaining;
            }
        } else {
            // The first step matters, but the detectives respond after the whole double move.
            score += legScore(pathFinder, state, threats, *mrX, legs[0], 0.35,
                              blackTicketsRemaining, state.getTurn(), 3.0);
            if (legs[0].ticket == state::BlackTicket) {
                --blackTicketsRemaining;
            }
            score += legScore(pathFinder, state, threats, *mrX, legs[1], 1.0,
                              blackTicketsRemaining, state.getTurn() + 1, 22.0);
            if (legs[1].ticket == state::BlackTicket) {
                --blackTicketsRemaining;
            }
            score -= doubleTicketCost(*mrX);
        }

        const Mobility finalMobility = evaluateMobility(
            state, *mrX, threats, legs.back().destination, blackTicketsRemaining);
        score += 0.8 * finalMobility.exits;
        score += 2.4 * finalMobility.safeExits;
        score -= 1.7 * finalMobility.threatenedExits;

        scores[i] = score;
        bestScore = std::max(bestScore, score);
    }

    std::vector<std::size_t> tiedCommands;
    for (std::size_t i = 0; i < scores.size(); ++i) {
        if (scores[i] == bestScore) {
            tiedCommands.push_back(i);
        }
    }
    if (tiedCommands.empty()) {
        return nullptr;
    }

    // Stable for the same game state, while allowing different tied choices across turns.
    const auto seed = static_cast<unsigned int>(state.getTurn() * 131 + player * 17 +
        state.getPlayers()[player]->getCurrentStationId());
    std::mt19937 random(seed);
    std::uniform_int_distribution<std::size_t> choose(0, tiedCommands.size() - 1);
    return std::move(commands[tiedCommands[choose(random)]]);
}

} // namespace ai
