
#include "MoveCommand.h"
#include "Engine.h"
#include "state/Player.h"
#include "state/MrX.h"

namespace engine {

    MoveCommand::MoveCommand(int playerId, int destinationId, state::Ticket ticketToUse)
    : Command(CommandType::MOVE, playerId),
        destination(destinationId), ticket(ticketToUse) {}

    MoveCommand::~MoveCommand() = default;

    int MoveCommand::getDestination() const {
        return destination;
    }

    state::Ticket MoveCommand::getTicket() const {
        return ticket;
    }

    // Joue le déplacement s'il respecte les règles
    bool MoveCommand::execute(Engine* engine) {
        state::GameState& gameState = engine->getState();

        const bool moveIsLegal = Rules::isLegalMove(gameState, playerId, destination, ticket);
        if (!moveIsLegal) {
            return false;                               // coup interdit : rien ne change
        }

        state::Player* player = gameState.getPlayers()[playerId];
        const int from = player->getCurrentStationId();       // station avant le déplacement
        const bool hasMoved = player->makeMove(destination, ticket);
        if (!hasMoved) {
            return false;
        }

        if (playerId != Rules::MRX_INDEX) {
            engine->updateTaken(from, destination);
        }

        // Mister X se montre s'il joue pendant un tour d'apparition
        auto* mrX = dynamic_cast<state::MrX*>(player);
        const bool playerIsMrX = (mrX != nullptr);
        const bool mrXShouldRevealPosition = Rules::isRevealTurn(gameState.getTurn());
        if (playerIsMrX && mrXShouldRevealPosition) {
            mrX->setLastKnownStationId(destination);
        }
        return true;
    }

    Json::Value MoveCommand::serialize() const {
        Json::Value v;
        v["type"] = static_cast<int>(commandType);
        v["player"] = playerId;
        v["destination"] = destination;
        v["ticket"] = static_cast<int>(ticket);
        return v;
    }

}
