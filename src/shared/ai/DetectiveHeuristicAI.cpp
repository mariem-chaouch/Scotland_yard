//
// Created by eya on 12/28/26.
//
#include "DetectiveHeuristicAI.h"

#include <climits>
#include <memory>
#include <unordered_map>
#include <vector>

#include "engine/Rules.h"
#include "engine/MoveCommand.h"
#include "engine/PassCommand.h"
#include "state/MrX.h"

namespace ai {
    namespace {
        const int FAR = 1000;   // "infinite" distance
    }

    DetectiveHeuristicAI::DetectiveHeuristicAI(const state::GameState& state, unsigned int seed)
        : HeuristicAI(state, seed)
    {
    }

    // Detective: get closer to the last KNOWN position of Mister X
    std::unique_ptr<engine::Command> DetectiveHeuristicAI::run(engine::Engine& engine, int player)
    {
        (void) engine;   // the command is returned: the caller executes it
        std::vector<std::pair<int, state::Ticket>> moves =
            engine::Rules::getLegalMoves(state, player);

        if (moves.empty())
            return std::make_unique<engine::PassCommand>(player);   // blocked

        const state::Board& board = state.getBoard();
        state::Player* me = state.getPlayers()[player];

        // Last revealed position of Mister X (0 = never seen). No cheating: never his real position.
        int target = 0;
        for (state::Player* p : state.getPlayers())
            if (auto* mrx = dynamic_cast<state::MrX*>(p))
                target = mrx->getLastKnownStationId();

        std::unordered_map<int, int> distToTarget;
        if (target > 0)
            distToTarget = pathFinder.getDistances(target);

        std::vector<std::pair<int, state::Ticket>> best;
        int bestScore = INT_MAX;                              // lower = better
        for (const auto& move : moves)
        {
            int score;
            if (target > 0)
            {
                auto it = distToTarget.find(move.first);
                score = (it != distToTarget.end() ? it->second : FAR) * 100;   // get closer
            }
            else
            {
                // No information yet: go to well-connected stations
                score = -static_cast<int>(board.getNeighbors(move.first).size()) * 100;
            }
            score -= me->getNbOfTickets(move.second);         // save rare tickets

            if (score < bestScore) { bestScore = score; best.clear(); }
            if (score == bestScore) best.push_back(move);
        }

        std::uniform_int_distribution<int> pick(0, best.size() - 1);
        const auto& chosen = best[pick(randgen)];
        return std::make_unique<engine::MoveCommand>(player, chosen.first, chosen.second);
    }
}