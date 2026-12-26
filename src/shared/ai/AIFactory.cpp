#include "AIFactory.h"
#include "RandomAI.h"
#include "MrXHeuristicAI.h"
#include "state/MrX.h"

namespace ai {

    std::unique_ptr<AI> AIFactory::create(AILevel level, const state::GameState& state,
                                          unsigned int seed, int player)
    {
        if (level == HUMAN)
            return nullptr;

        bool isMrX = dynamic_cast<state::MrX*>(state.getPlayers()[player]) != nullptr;

        if (level == HEURISTIC && isMrX)
            return std::make_unique<MrXHeuristicAI>(state, seed);

        //TODO : DetectiveHeuristicAI and AdvancedAI
        return std::make_unique<RandomAI>(state, seed);
    }
}