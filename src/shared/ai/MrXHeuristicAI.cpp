//
// Created by eya on 12/17/26.
//
#include "MrXHeuristicAI.h"

#include <algorithm>
#include <memory>
#include <unordered_map>
#include <vector>

#include "engine/Rules.h"
#include "engine/MoveCommand.h"
#include "engine/DoubleMoveCommand.h"
#include "engine/PassCommand.h"

namespace ai {
    namespace {
        const int FAR = 1000;   // "infinite" distance

        // A possible move for Mister X, with its score
        struct Candidate {
            int score;
            bool isDouble;
            int firstDestination;
            state::Ticket firstTicket;
            int secondDestination;
            state::Ticket secondTicket;
        };
    }

    MrXHeuristicAI::MrXHeuristicAI(const state::GameState& state, unsigned int seed)
        : HeuristicAI(state, seed)
    {
    }

    // Distance between a station and the closest detective
    int MrXHeuristicAI::nearestDetective(int station, int player) const
    {
        std::unordered_map<int, int> dist = pathFinder.getDistances(station);
        const auto& players = state.getPlayers();

        int nearest = FAR;
        for (unsigned int i = 0; i < players.size(); i++)
        {
            if (static_cast<int>(i) == player)
                continue;                                     // Mister X himself
            auto it = dist.find(players[i]->getCurrentStationId());
            if (it != dist.end())
                nearest = std::min(nearest, it->second);
        }
        return nearest;
    }

    // Mister X: choose the move that takes him furthest from the closest detective
    std::unique_ptr<engine::Command> MrXHeuristicAI::run(engine::Engine& engine, int player)
    {
        (void) engine;   // the command is returned: the caller executes it
        const state::Board& board = state.getBoard();
        std::vector<Candidate> candidates;

        // Single moves
        for (const auto& m : engine::Rules::getLegalMoves(state, player))
        {
            int score = nearestDetective(m.first, player) * 100
                      + board.getNeighbors(m.first).size();
            if (m.second == state::BlackTicket)
                score -= 50;                                  // save Black tickets
            candidates.push_back({score, false, m.first, m.second, 0, m.second});
        }

        // Double moves: only worth it if they really gain distance
        for (const auto& d : engine::Rules::getLegalDoubleMoves(state, player))
        {
            int second = std::get<2>(d);
            int score = nearestDetective(second, player) * 100
                      + board.getNeighbors(second).size()
                      - 150;                                  // cost of a double ticket
            if (std::get<1>(d) == state::BlackTicket) score -= 50;
            if (std::get<3>(d) == state::BlackTicket) score -= 50;
            candidates.push_back({score, true, std::get<0>(d), std::get<1>(d),
                                  second, std::get<3>(d)});
        }

        if (candidates.empty())
            return std::make_unique<engine::PassCommand>(player);   // blocked

        // Highest score; random choice in case of a tie
        int bestScore = candidates[0].score;
        for (const Candidate& c : candidates)
            bestScore = std::max(bestScore, c.score);

        std::vector<Candidate> best;
        for (const Candidate& c : candidates)
            if (c.score == bestScore)
                best.push_back(c);

        std::uniform_int_distribution<int> pick(0, best.size() - 1);
        const Candidate& chosen = best[pick(randgen)];

        if (chosen.isDouble)
            return std::make_unique<engine::DoubleMoveCommand>(
                player, chosen.firstDestination, chosen.firstTicket,
                chosen.secondDestination, chosen.secondTicket);

        return std::make_unique<engine::MoveCommand>(
            player, chosen.firstDestination, chosen.firstTicket);
    }
}