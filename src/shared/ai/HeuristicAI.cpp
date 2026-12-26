//
// Created by eya on 12/17/26.
//
#include "HeuristicAI.h"

namespace ai {

    // Common part of both heuristics: the PathFinder and the random generator
    HeuristicAI::HeuristicAI(const state::GameState& state, unsigned int seed)
        : AI(state), randgen(seed), pathFinder(state.getBoard())
    {
    }
}