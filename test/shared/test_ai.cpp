#include <boost/test/unit_test.hpp>
#include "../../src/shared/ai/RandomAI.h"
#include "../../src/shared/engine/Engine.h"
#include "../../src/shared/engine/Rules.h"
#include "../../src/shared/engine/StartCommand.h"

static void placeAll(engine::Engine& e, unsigned int seed = 1234)
{
    e.init();
    const int nbOfPlayers = (int) e.getState().getPlayers().size();
    auto starts = engine::Rules::drawStartStations(nbOfPlayers, seed);
    for (int playerId = 0; playerId < nbOfPlayers; ++playerId)
    {
        e.addCommand(std::make_unique<engine::StartCommand>(playerId, starts[playerId]));
        e.update();
    }
}

