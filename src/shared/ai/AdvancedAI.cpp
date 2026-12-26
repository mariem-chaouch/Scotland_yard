#include "AdvancedAI.h"

namespace ai {

AdvancedAI::AdvancedAI(const state::GameState& state)
    : AI(state), pathFinder(state.getBoard()), maxDepth(3) {}

AdvancedAI::~AdvancedAI() = default;

const PathFinder& AdvancedAI::getPathFinder() const {
    return pathFinder;
}

int AdvancedAI::getMaxDepth() const {
    return maxDepth;
}

void AdvancedAI::setMaxDepth(int newMaxDepth) {
    maxDepth = newMaxDepth;
}

} // namespace ai
