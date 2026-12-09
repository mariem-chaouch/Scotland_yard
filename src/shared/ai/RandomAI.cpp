//
// Created by eya on 12/4/26.
//
#include "RandomAI.h"

#include <memory>
#include <vector>

#include "engine/Engine.h"
#include "engine/Rules.h"
#include "engine/MoveCommand.h"
#include "engine/PassCommand.h"

namespace ai {

    // La graine permet de rejouer exactement la même partie
    RandomAI::RandomAI(int seed) : randgen(seed)
    {
    }

    // Joue un coup légal tiré au hasard pour le joueur donné
    void RandomAI::run(engine::Engine& engine, int player)
    {
        std::vector<std::pair<int, state::Ticket>> moves =
            engine::Rules::getLegalMoves(engine.getState(), player);

        if (moves.empty())
        {
            // Aucun coup possible : le joueur passe
            engine.addCommand(std::make_unique<engine::PassCommand>(player));
        }
        else
        {
            std::uniform_int_distribution<int> pick(0, moves.size() - 1);
            const std::pair<int, state::Ticket>& move = moves[pick(randgen)];
            engine.addCommand(std::make_unique<engine::MoveCommand>(
                player, move.first, move.second));
        }

        engine.update();   // le moteur vérifie et exécute la commande
    }
}
