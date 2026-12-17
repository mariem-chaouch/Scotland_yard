#include "AIFactory.h"
#include "RandomAI.h"

namespace ai {

    std::unique_ptr<AI> AIFactory::create(AILevel level, const state::GameState& state,
                                          unsigned int seed, int player)
    {
        if (level == HUMAN)
            return nullptr;

        //TODO : Ajouter Heuristic et advanced
        return std::make_unique<RandomAI>(state, seed);
    }
}