#include "DoubleMoveCommand.h"
#include "Engine.h"
#include "state/MrX.h"

namespace engine {
    // Les deux MoveCommand sont créées à partir des paramètres
    DoubleMoveCommand::DoubleMoveCommand(int playerId, int firstDestination, state::Ticket firstTicket,
        int secondDestination, state::Ticket secondTicket)
            : Command(CommandType::DOUBLE_MOVE, playerId),
                firstMoveCommand(playerId, firstDestination, firstTicket),
                     secondMoveCommand(playerId, secondDestination, secondTicket) {}

    DoubleMoveCommand::~DoubleMoveCommand() = default;

    bool DoubleMoveCommand::execute(Engine* engine) {
        state::GameState& game = engine->getState();

        // Les deux coups sont vérifiés AVANT d'en jouer un seul
        if (!Rules::isLegalDoubleMove(game, playerId,firstMoveCommand.getDestination(),
            firstMoveCommand.getTicket(),secondMoveCommand.getDestination(),
            secondMoveCommand.getTicket())) {
            return false;
        }

        // Seul Mister X peut jouer un Coup double : isLegalDoubleMove rejette les détectives
        auto* mrx = dynamic_cast<state::MrX*>(game.getPlayers()[playerId]);
        if (mrx == nullptr) {
            return false;
        }

        // 1er déplacement au tour courant (la révélation est faite par MoveCommand)
        const int turn = game.getTurn();
        if (!firstMoveCommand.execute(engine)) {
            return false;                       // rien n'a encore changé
        }

        // Le Coup double compte pour deux tours
        game.setTurn(turn + 1);
        if (!secondMoveCommand.execute(engine)) {
            // Cas théoriquement impossible (déjà validé par isLegalDoubleMove)
            return false;
        }

        mrx->useDoubleTicket();
        return true;
    }

    Json::Value DoubleMoveCommand::serialize() const {
        Json::Value v;
        v["type"] = static_cast<int>(commandType);
        v["player"] = playerId;
        v["first"] = firstMoveCommand.serialize();
        v["second"] = secondMoveCommand.serialize();
        return v;
    }

}