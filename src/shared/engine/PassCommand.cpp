//
// Created by 33651 on 12/11/2026.
//
#include "PassCommand.h"
#include "Engine.h"

namespace engine {
    PassCommand::PassCommand(int playerId)
    : Command(CommandType::PASS, playerId) {}

    PassCommand::~PassCommand() = default;

    bool PassCommand::execute(Engine* engine) {
        return Rules::isLegalPass(engine->getState(), playerId);
    }

    Json::Value PassCommand::serialize() const {
        Json::Value v;
        v["type"] = static_cast<int>(commandType);
        v["player"] = playerId;
        return v;
    }
}