//
// Created by eya on 12/4/26.
//
#include "RandomAI.h"

#include <memory>
#include <vector>

#include "engine/MoveCommand.h"
#include "engine/PassCommand.h"

namespace ai {
    // La graine permet de rejouer exactement la même partie
    RandomAI::RandomAI(const state::GameState &state, int seed) : AI(state), randgen(seed){
    }

    std::unique_ptr<engine::Command> RandomAI::run(engine::Engine& engine, int player){
        std::vector<std::unique_ptr<engine::Command>> commands;
        listCommands(commands, player);        // coups légaux + éventuellement double moves

        if (commands.empty())
            return std::make_unique<engine::PassCommand>(player);

        std::uniform_int_distribution<std::size_t> pick(0, commands.size() - 1);
        return std::move(commands[pick(randgen)]);
    }
}
