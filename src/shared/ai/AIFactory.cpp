#include "AIFactory.h"
#include "RandomAI.h"
#include "MrXHeuristicAI.h"
#include "DetectiveHeuristicAI.h"
#include "state/MrX.h"

namespace ai {

    std::unique_ptr<AI> AIFactory::create(AILevel level, const state::GameState& state,
                                          unsigned int seed, int player)
    {
        if (level == HUMAN)
            return nullptr;

        if (level == HEURISTIC)
        {
            // A different heuristic depending on the player's role
            bool isMrX = dynamic_cast<state::MrX*>(state.getPlayers()[player]) != nullptr;
            if (isMrX)
                return std::make_unique<MrXHeuristicAI>(state, seed);
            return std::make_unique<DetectiveHeuristicAI>(state, seed);
        }

        //TODO : AdvancedAI
        return std::make_unique<RandomAI>(state, seed);
    }
}