// AI.cpp
#include "AI.h"

#include <algorithm>

#include "engine/DoubleMoveCommand.h"
#include "engine/Rules.h"
#include "engine/MoveCommand.h"
#include "state/MrX.h"

namespace ai {

    AI::AI(const state::GameState& state) : state(state) {}

    AI::~AI() {
    }


    void AI::listCommands(std::vector<std::unique_ptr<engine::Command>>& list, int player)
    {
        for (const auto& m : engine::Rules::getLegalMoves(state, player))
            list.push_back(std::make_unique<engine::MoveCommand>(player, m.first, m.second));

        for (const auto& d : engine::Rules::getLegalDoubleMoves(state, player))
            list.push_back(std::make_unique<engine::DoubleMoveCommand>(
                player, std::get<0>(d), std::get<1>(d), std::get<2>(d), std::get<3>(d)));
    }

    void AI::update() {}

}
