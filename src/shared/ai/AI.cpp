// AI.cpp
#include "AI.h"

#include "engine/Rules.h"
#include "engine/MoveCommand.h"

namespace ai {

    AI::AI(const state::GameState& state) : state(state) {}

    AI::~AI() {
    }

    void AI::listCommands(std::vector<std::unique_ptr<engine::Command>>& list, int player){
        for (const auto& move : engine::Rules::getLegalMoves(state, player)) {
            list.push_back(std::make_unique<engine::MoveCommand>(player, move.first, move.second));
        }
    }
    void AI::update() {}

}