#include <boost/test/unit_test.hpp>

#include "../../src/client/render/PlayersLayer.h"
#include "../../src/client/render/BoardLayer.h"
#include "../../src/shared/state/GameState.h"
#include "state/MrX.h"

using namespace render;
using namespace state;

BOOST_AUTO_TEST_CASE(TestPlayersLayerConstruction)
{
  GameState gameState;

  BoardLayer boardLayer(gameState);

  PlayersLayer playersLayer(gameState, boardLayer);

  BOOST_CHECK(true);
}

BOOST_AUTO_TEST_CASE(TestPlayersLayerInitialization)
{
  GameState gameState;

  BoardLayer boardLayer(gameState);

  PlayersLayer playersLayer(gameState, boardLayer);

  BOOST_CHECK_NO_THROW(playersLayer.init());
}

BOOST_AUTO_TEST_CASE(TestPlayersLayerDrawsUnknownDetectiveColorAndHidesMrX)
{
  GameState gameState;
  BoardLayer boardLayer(gameState);
  boardLayer.init();

  sf::RenderTexture target;
  BOOST_REQUIRE(target.create(640, 480));
  boardLayer.draw(target);
  const auto bounds = boardLayer.getMapBounds();

  const auto players = gameState.getPlayers();
  BOOST_REQUIRE_GE(players.size(), 2);
  players[0]->setCurrentStationId(5);
  players[1]->setCurrentStationId(1);
  players[1]->setColor("purple");
    gameState.setCurrentPlayer(players[1]);
  PlayersLayer playersLayer(gameState, boardLayer);
  playersLayer.init();
  target.clear(sf::Color::Magenta);
  playersLayer.draw(target);
  target.display();
  const auto image = target.getTexture().copyToImage();

  const auto colorAtStation = [&](int id) {
    const auto position = gameState.getBoard().getStation(id).getPosition();
    return image.getPixel(
        static_cast<unsigned>(bounds.left + position.x * bounds.width),
        static_cast<unsigned>(bounds.top + position.y * bounds.height));
  };
  BOOST_CHECK(colorAtStation(1) == sf::Color::White);
  BOOST_CHECK(colorAtStation(5) == sf::Color::Magenta);
}
BOOST_AUTO_TEST_CASE(TestPlayersLayerUpdate)
{
  GameState gameState;

  BoardLayer boardLayer(gameState);

  PlayersLayer playersLayer(gameState, boardLayer);

  BOOST_CHECK_NO_THROW(playersLayer.update());
}
BOOST_AUTO_TEST_CASE(TestPlayersLayerObserverNotification)
{
  GameState gameState;

  BoardLayer boardLayer(gameState);

  PlayersLayer playersLayer(gameState, boardLayer);
  playersLayer.init();

  const auto players = gameState.getPlayers();

  BOOST_REQUIRE_GE(players.size(), 2);

  gameState.addObserver(&playersLayer);

  BOOST_CHECK_NO_THROW(
      gameState.setCurrentPlayer(players[1])
  );

  gameState.removeObserver(&playersLayer);

  BOOST_CHECK(
      gameState.getCurrentPlayer() == players[1]
  );
}

BOOST_AUTO_TEST_CASE(TestPlayersLayerRefreshesPawnAfterObserverNotification)
{
  GameState gameState;
  BoardLayer boardLayer(gameState);
  boardLayer.init();
  PlayersLayer playersLayer(gameState, boardLayer);
  playersLayer.init();

  const auto players = gameState.getPlayers();
  players[1]->setCurrentStationId(1);
  gameState.setCurrentPlayer(players[0]);
  gameState.addObserver(&playersLayer);

  sf::RenderTexture target;
  BOOST_REQUIRE(target.create(1920, 1080));
  target.clear(sf::Color::Magenta);
  playersLayer.draw(target);
  target.display();
  const auto before = target.getTexture().copyToImage();

  players[1]->setCurrentStationId(10);
  gameState.setTurn(gameState.getTurn() + 1); // Notifies and rebuilds cached pawns.

  target.clear(sf::Color::Magenta);
  playersLayer.draw(target);
  target.display();
  const auto after = target.getTexture().copyToImage();
  gameState.removeObserver(&playersLayer);

  bool imageChanged = false;
  for (unsigned int y = 0; y < before.getSize().y && !imageChanged; ++y)
    for (unsigned int x = 0; x < before.getSize().x; ++x)
      if (before.getPixel(x, y) != after.getPixel(x, y)) {
        imageChanged = true;
        break;
      }
  BOOST_CHECK(imageChanged);
}
BOOST_AUTO_TEST_CASE(TestPlayersLayerDrawPawn)
{
  GameState gameState;

  BoardLayer boardLayer(gameState);

  boardLayer.init();

  sf::RenderTexture target;
  BOOST_REQUIRE(target.create(1920, 1080));

  boardLayer.draw(target);

  PlayersLayer playersLayer(gameState, boardLayer);
  playersLayer.init();

  target.clear(sf::Color::Magenta);

  playersLayer.drawPawn(
      target,
      100,
      sf::Color::Blue
  );

  target.display();

  const auto bounds = boardLayer.getMapBounds();

  const auto position =
      gameState.getBoard().getStation(100).getPosition();

  const auto image = target.getTexture().copyToImage();

  const unsigned int x = static_cast<unsigned int>(
      bounds.left + position.x * bounds.width
  );

  const unsigned int y = static_cast<unsigned int>(
      bounds.top + position.y * bounds.height
  );

  BOOST_CHECK(
      image.getPixel(x, y) == sf::Color::Blue
  );
}
BOOST_AUTO_TEST_CASE(TestPlayersLayerShowsMrXDuringHisTurn)
{
    GameState gameState;

    BoardLayer boardLayer(gameState.getBoard());
    boardLayer.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));

    boardLayer.draw(target);

    const auto players = gameState.getPlayers();

    BOOST_REQUIRE(!players.empty());

    auto* mrx = dynamic_cast<MrX*>(players[0]);

    BOOST_REQUIRE(mrx != nullptr);

    mrx->setCurrentStationId(5);

    gameState.setCurrentPlayer(mrx);

    PlayersLayer playersLayer(gameState, boardLayer);

    target.clear(sf::Color::Magenta);

    playersLayer.draw(target);

    target.display();

    const auto image = target.getTexture().copyToImage();

    const auto bounds = boardLayer.getMapBounds();

    const auto position =
        gameState.getBoard().getStation(5).getPosition();

    const unsigned int x = static_cast<unsigned int>(
        bounds.left + position.x * bounds.width
    );

    const unsigned int y = static_cast<unsigned int>(
        bounds.top + position.y * bounds.height
    );

    BOOST_CHECK(image.getPixel(x, y) == sf::Color::White);
}