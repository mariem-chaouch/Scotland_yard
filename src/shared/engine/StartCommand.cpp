#include "StartCommand.h"
#include "Engine.h"
#include "state/Player.h"

namespace engine {
    StartCommand::StartCommand(int playerId, int stationId)
        : Command(CommandType::START, playerId), station(stationId) {}

    StartCommand::~StartCommand() = default;

    bool StartCommand::execute(Engine* engine) {
        state::GameState& game = engine->getState();

        const bool isStartLegal = Rules::isLegalStart(game, playerId, station);
        if (!isStartLegal) {
            return false;
        }

        state::Player* player = game.getPlayers()[playerId];
        const int from = player->getCurrentStationId();   // 0 si pas encore placé
        player->setCurrentStationId(station);

        if (playerId != Rules::MRX_INDEX) {
            engine->updateTaken(from, station); // saute from si NO_STATION
        }
        return true;
    }

    Json::Value StartCommand::serialize() const {
        Json::Value v;
        v["type"] = static_cast<int>(commandType);
        v["player"] = playerId;
        v["station"] = station;
        return v;
    }
}
