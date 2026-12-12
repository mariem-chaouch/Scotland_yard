#include <boost/test/unit_test.hpp>

#include <functional>
#include "state/GameState.h"
#include "state/Observer.h"
#include "engine/Engine.h"
#include "engine/StartCommand.h"
#include "engine/MoveCommand.h"

namespace {
class CountingObserver : public state::Observer {
public:
    int notifications = 0;
    std::function<void()> callback;

    void update() override {
        ++notifications;
        if (callback)
            callback();
    }
};
}

BOOST_AUTO_TEST_CASE(ObserverReceivesNotificationsForGameStateChanges)
{
    state::GameState game;
    CountingObserver observer;

    game.addObserver(&observer);
    game.addObserver(&observer); // Duplicate subscriptions are ignored.

    game.setTurn(1);
    BOOST_CHECK_EQUAL(observer.notifications, 1);

    const auto players = game.getPlayers();
    game.setCurrentPlayer(players[1]);
    BOOST_CHECK_EQUAL(observer.notifications, 2);

    game.setStationTaken(13, true);
    BOOST_CHECK_EQUAL(observer.notifications, 3);

    // No notification if a setter does not change the state.
    game.setTurn(1);
    game.setCurrentPlayer(players[1]);
    game.setStationTaken(13, true);
    BOOST_CHECK_EQUAL(observer.notifications, 3);

    game.removeObserver(&observer);
    game.setTurn(2);
    BOOST_CHECK_EQUAL(observer.notifications, 3);
}

BOOST_AUTO_TEST_CASE(ObserverCanUnsubscribeDuringNotification)
{
    state::GameState game;
    CountingObserver first;
    CountingObserver second;
    first.callback = [&] { game.removeObserver(&second); };
    game.addObserver(&first);
    game.addObserver(&second);

    BOOST_CHECK_NO_THROW(game.setTurn(1));
    BOOST_CHECK_EQUAL(first.notifications, 1);
    BOOST_CHECK_EQUAL(second.notifications, 0);
}

BOOST_AUTO_TEST_CASE(EngineNotifiesAfterSuccessfulStateChangingCommand)
{
    engine::Engine engine;
    state::GameState& game = engine.getState();
    CountingObserver observer;
    game.addObserver(&observer);

    engine.addCommand(std::make_unique<engine::StartCommand>(0, 50));
    engine.update();

    BOOST_CHECK_EQUAL(game.getPlayers()[0]->getCurrentStationId(), 50);
    BOOST_CHECK_EQUAL(observer.notifications, 1);
    // The command advances the current player, which notifies observers.
}

BOOST_AUTO_TEST_CASE(EngineNotifiesAfterMoveChangesPositionAndTickets)
{
    engine::Engine engine;
    const int starts[] = {50, 13, 26, 29, 34};
    for (int player = 0; player < 5; ++player) {
        engine.addCommand(std::make_unique<engine::StartCommand>(player, starts[player]));
        engine.update();
    }

    state::GameState& game = engine.getState();
    auto* mrX = game.getPlayers()[0];
    CountingObserver observer;
    game.addObserver(&observer);

    engine.addCommand(std::make_unique<engine::MoveCommand>(0, 49, state::TaxiTicket));
    engine.update();

    BOOST_CHECK_EQUAL(mrX->getCurrentStationId(), 49);
    BOOST_CHECK_EQUAL(observer.notifications, 1);
    // Moving Mr X advances the current player and sends the notification.
}

BOOST_AUTO_TEST_CASE(EngineSendsOneNotificationAfterDetectiveMove)
{
    engine::Engine engine;
    const int starts[] = {50, 13, 26, 29, 34};
    for (int player = 0; player < 5; ++player) {
        engine.addCommand(std::make_unique<engine::StartCommand>(player, starts[player]));
        engine.update();
    }

    engine.addCommand(std::make_unique<engine::MoveCommand>(0, 49, state::TaxiTicket));
    engine.update(); // Advance from Mr X to the first detective.

    state::GameState& game = engine.getState();
    auto* detective = game.getPlayers()[1];
    CountingObserver observer;
    observer.callback = [&] {
        BOOST_CHECK_EQUAL(detective->getCurrentStationId(), 14);
        BOOST_CHECK(!game.getBoard().isStationTaken(13));
        BOOST_CHECK(game.getBoard().isStationTaken(14));
    };
    game.addObserver(&observer);

    engine.addCommand(std::make_unique<engine::MoveCommand>(1, 14, state::TaxiTicket));
    engine.update();

    BOOST_CHECK_EQUAL(observer.notifications, 1);
    game.removeObserver(&observer);
}

BOOST_AUTO_TEST_CASE(EngineDoesNotNotifyForRejectedMove)
{
    engine::Engine engine;
    CountingObserver observer;
    engine.getState().addObserver(&observer);

    engine.addCommand(std::make_unique<engine::MoveCommand>(0, 78, state::TaxiTicket));
    engine.update();

    BOOST_CHECK_EQUAL(observer.notifications, 0);
    engine.getState().removeObserver(&observer);
}
