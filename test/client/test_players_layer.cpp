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

  BoardLayer boardLayer(gameState.getBoard());

  PlayersLayer playersLayer(gameState, boardLayer);

  BOOST_CHECK(true);
}

BOOST_AUTO_TEST_CASE(TestPlayersLayerInitialization)
{
  GameState gameState;

  BoardLayer boardLayer(gameState.getBoard());

  PlayersLayer playersLayer(gameState, boardLayer);

  BOOST_CHECK_NO_THROW(playersLayer.init());
}

BOOST_AUTO_TEST_CASE(TestPlayersLayerDrawsUnknownDetectiveColorAndHidesMrX)
{
    GameState gameState;
    BoardLayer boardLayer(gameState.getBoard());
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

    PlayersLayer playersLayer(gameState, boardLayer);

    const auto colorAtStation = [&](const sf::Image& image, int id) {
        const auto position = gameState.getBoard().getStation(id).getPosition();
        return image.getPixel(
            static_cast<unsigned>(bounds.left + position.x * bounds.width),
            static_cast<unsigned>(bounds.top + position.y * bounds.height));
    };
    const auto render = [&]() {
        target.clear(sf::Color::Magenta);
        playersLayer.draw(target);
        target.display();
        return target.getTexture().copyToImage();
    };

    // Tour d'un détective, Mister X jamais révélé : il est caché
    gameState.setCurrentPlayer(players[1]);
    auto image = render();
    BOOST_CHECK(colorAtStation(image, 1) == sf::Color::White);     // couleur inconnue : blanc
    BOOST_CHECK(colorAtStation(image, 5) == sf::Color::Magenta);   // Mister X caché

    // Tour de Mister X : sa vraie position apparaît, en blanc
    gameState.setCurrentPlayer(players[0]);
    image = render();
    BOOST_CHECK(colorAtStation(image, 5) == sf::Color::White);
}

BOOST_AUTO_TEST_CASE(TestPlayersLayerUpdate)
{
  GameState gameState;

  BoardLayer boardLayer(gameState.getBoard());

  PlayersLayer playersLayer(gameState, boardLayer);

  BOOST_CHECK_NO_THROW(playersLayer.update());
}
BOOST_AUTO_TEST_CASE(TestPlayersLayerObserverNotification)
{
  GameState gameState;

  BoardLayer boardLayer(gameState.getBoard());

  PlayersLayer playersLayer(gameState, boardLayer);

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
BOOST_AUTO_TEST_CASE(TestPlayersLayerDrawPawn)
{
  GameState gameState;

  BoardLayer boardLayer(gameState.getBoard());

  boardLayer.init();

  sf::RenderTexture target;
  BOOST_REQUIRE(target.create(1920, 1080));

  boardLayer.draw(target);

  PlayersLayer playersLayer(gameState, boardLayer);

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

static sf::Vector2u stationPixel(render::BoardLayer& layer, const state::Board& board, int id)
{
    const auto bounds = layer.getMapBounds();
    const auto p = board.getStation(id).getPosition();
    return { static_cast<unsigned int>(bounds.left + p.x * bounds.width),
             static_cast<unsigned int>(bounds.top + p.y * bounds.height) };
}

BOOST_AUTO_TEST_CASE(TestPlayersLayerMrXDisplay)
{
    state::GameState gameState;
    render::BoardLayer boardLayer(gameState.getBoard());
    boardLayer.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));
    boardLayer.draw(target);                 // positionne la carte

    render::PlayersLayer layer(gameState, boardLayer);
    layer.init();

    const auto players = gameState.getPlayers();
    BOOST_REQUIRE_GE(players.size(), 2);
    auto* mrx = dynamic_cast<state::MrX*>(players[0]);
    BOOST_REQUIRE(mrx != nullptr);

    // Détectives loin des stations testées
    int far = 100;
    for (size_t i = 1; i < players.size(); ++i)
        players[i]->setCurrentStationId(far++);

    mrx->setCurrentStationId(10);
    mrx->setLastKnownStationId(20);

    const auto actual = stationPixel(boardLayer, gameState.getBoard(), 10);
    const auto known  = stationPixel(boardLayer, gameState.getBoard(), 20);
    const float dx = float(actual.x) - float(known.x);
    const float dy = float(actual.y) - float(known.y);
    BOOST_REQUIRE_GT(dx * dx + dy * dy, 60.f * 60.f);   // les deux pions ne se chevauchent pas

    auto render = [&]() {
        target.clear(sf::Color::Transparent);
        layer.draw(target);
        target.display();
        return target.getTexture().copyToImage();
    };

    // Tour de Mister X : sa vraie position, pas la dernière connue
    gameState.setCurrentPlayer(players[0]);
    auto image = render();
    BOOST_CHECK(image.getPixel(actual.x, actual.y) != sf::Color::Transparent);
    BOOST_CHECK(image.getPixel(known.x, known.y) == sf::Color::Transparent);

    // Tour d'un détective : la dernière position connue
    gameState.setCurrentPlayer(players[1]);
    image = render();
    BOOST_CHECK(image.getPixel(actual.x, actual.y) == sf::Color::Transparent);
    BOOST_CHECK(image.getPixel(known.x, known.y) != sf::Color::Transparent);

    // Jamais vu : rien
    mrx->setLastKnownStationId(state::MrX::NEVER_SEEN);
    image = render();
    BOOST_CHECK(image.getPixel(actual.x, actual.y) == sf::Color::Transparent);
    BOOST_CHECK(image.getPixel(known.x, known.y) == sf::Color::Transparent);
}
