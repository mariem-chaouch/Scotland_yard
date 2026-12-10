#include <boost/test/unit_test.hpp>

#include <algorithm>

#include "../../src/client/render/BoardLayer.h"
#include "../../src/shared/state/Board.h"
#include "state/GameState.h"

using namespace render;
using namespace state;

BOOST_AUTO_TEST_CASE(TestBoardLayerConstruction)
{
    GameState gameState;
    BoardLayer boardLayer(gameState);

    BOOST_CHECK(boardLayer.getMapBounds() == sf::FloatRect{});
}
BOOST_AUTO_TEST_CASE(TestBoardLayerDrawsSelectionUntilOutsideClick)
{
    GameState gameState;
    const Board& board = gameState.getBoard();

    BoardLayer boardLayer(gameState);
  boardLayer.init();

  sf::RenderTexture target;
  BOOST_REQUIRE(target.create(640, 480));

  const auto drawBoard = [&] {
    target.clear(sf::Color::Black);
    boardLayer.draw(target);
    boardLayer.drawSelection(target);
    target.display();
    return target.getTexture().copyToImage();
  };

  const auto withoutSelection = drawBoard();
  const auto bounds = boardLayer.getMapBounds();
  BOOST_REQUIRE_GT(bounds.width, 0.f);
  BOOST_REQUIRE_GT(bounds.height, 0.f);
  const auto station = board.getStation(100).getPosition();
  BOOST_REQUIRE(boardLayer.selectStationAt({
      bounds.left + station.x * bounds.width,
      bounds.top + station.y * bounds.height
  }));

  const auto withSelection = drawBoard();
  const auto pixelData = withoutSelection.getPixelsPtr();
  const auto byteCount = target.getSize().x * target.getSize().y * 4;
  BOOST_CHECK(!std::equal(pixelData, pixelData + byteCount, withSelection.getPixelsPtr()));

  BOOST_REQUIRE(!boardLayer.selectStationAt({bounds.left - 100.f, bounds.top - 100.f}));
  const auto afterOutsideClick = drawBoard();
  BOOST_CHECK(std::equal(pixelData, pixelData + byteCount, afterOutsideClick.getPixelsPtr()));
}

BOOST_AUTO_TEST_CASE(TestBoardLayerSkipsEmptyMapTexture)
{
    class BoardLayerWithEmptyMap : public BoardLayer
    {
    public:
        explicit BoardLayerWithEmptyMap(const GameState& gameState)
            : BoardLayer(gameState)
        {
            textures.push_back(std::make_unique<sf::Texture>());
        }
    };

    GameState gameState;
    BoardLayerWithEmptyMap boardLayer(gameState);

  sf::RenderTexture target;
  BOOST_REQUIRE(target.create(320, 240));
  target.clear(sf::Color::Magenta);
  boardLayer.draw(target);
  target.display();

  const auto image = target.getTexture().copyToImage();
  const auto pixels = image.getPixelsPtr();
  const auto byteCount = image.getSize().x * image.getSize().y * 4;
  sf::Image expected;
  expected.create(image.getSize().x, image.getSize().y, sf::Color::Magenta);
  BOOST_CHECK(std::equal(pixels, pixels + byteCount, expected.getPixelsPtr()));
}

BOOST_AUTO_TEST_CASE(TestBoardLayerTransportSelection)
{
    GameState gameState;
    const Board& board = gameState.getBoard();

    BoardLayer layer(gameState);
    layer.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));

    layer.draw(target);

    const auto bounds = layer.getMapBounds();

    const auto position =
        board.getStation(100).getPosition();

    const sf::Vector2f center(
        bounds.left + position.x * bounds.width,
        bounds.top + position.y * bounds.height
    );

    // First sector
    BOOST_REQUIRE(layer.selectStationAt(center));

    BOOST_CHECK_EQUAL(
        layer.getTransportFromSelection({
            center.x,
            center.y - 30.f
        }),
        0
    );

    // Selection must disappear
    BOOST_CHECK_EQUAL(
        layer.getTransportFromSelection(center),
        -1
    );

    // Second sector
    BOOST_REQUIRE(layer.selectStationAt(center));

    BOOST_CHECK_EQUAL(
        layer.getTransportFromSelection({
            center.x,
            center.y + 30.f
        }),
        2
    );

    // Third sector
    BOOST_REQUIRE(layer.selectStationAt(center));

    BOOST_CHECK_EQUAL(
        layer.getTransportFromSelection({
            center.x - 30.f,
            center.y
        }),
        3
    );
}

static sf::Vector2f stationPixel(render::BoardLayer& layer, const state::Board& board, int id)
{
    const auto bounds = layer.getMapBounds();
    const auto p = board.getStation(id).getPosition();
    return { bounds.left + p.x * bounds.width, bounds.top + p.y * bounds.height };
}

// La carte n'a une position qu'après un draw
static void prepare(render::BoardLayer& layer, sf::RenderTexture& target)
{
    BOOST_REQUIRE_NO_THROW(layer.init());
    BOOST_REQUIRE(target.create(1920, 1080));
    layer.draw(target);
}

BOOST_AUTO_TEST_CASE(TestBoardLayerSelectedStationId)
{
    state::GameState gameState;
    render::BoardLayer layer(gameState);
    sf::RenderTexture target;
    prepare(layer, target);

    BOOST_CHECK_EQUAL(layer.getSelectedStationId(), -1);

    BOOST_CHECK(layer.selectStationAt(stationPixel(layer, gameState.getBoard(), 10)));
    BOOST_CHECK_EQUAL(layer.getSelectedStationId(), 10);

    // Clic dans le vide : la sélection est effacée
    BOOST_CHECK(!layer.selectStationAt({-100.f, -100.f}));
    BOOST_CHECK_EQUAL(layer.getSelectedStationId(), -1);
}

BOOST_AUTO_TEST_CASE(TestBoardLayerWheelWithBlackTicket)
{
    state::GameState gameState;
    render::BoardLayer layer(gameState);
    sf::RenderTexture target;
    prepare(layer, target);

    const sf::Vector2f c = stationPixel(layer, gameState.getBoard(), 10);

    // Roue à 4 parts, en partant du haut, dans le sens horaire
    const sf::Vector2f offsets[4] = { {20, -20}, {20, 20}, {-20, 20}, {-20, -20} };
    for (int expected = 0; expected < 4; ++expected)
    {
        BOOST_REQUIRE(layer.selectStationAt(c));
        BOOST_CHECK_EQUAL(layer.getTransportFromSelection(c + offsets[expected]), expected);
    }

    // Clic hors de la roue
    BOOST_REQUIRE(layer.selectStationAt(c));
    BOOST_CHECK_EQUAL(layer.getTransportFromSelection(c + sf::Vector2f(200.f, 0.f)), -1);

    // La roue est dessinée sans erreur
    BOOST_CHECK_NO_THROW(layer.draw(target));
}

BOOST_AUTO_TEST_CASE(TestBoardLayerWheelWithoutBlackTicket)
{
    state::GameState gameState;
    render::BoardLayer layer(gameState);
    gameState.setCurrentPlayer(gameState.getPlayers()[1]);
    sf::RenderTexture target;
    prepare(layer, target);

    const sf::Vector2f c = stationPixel(layer, gameState.getBoard(), 10);

    // Roue à 3 parts : 0, 1, 2, jamais 3
    const sf::Vector2f offsets[3] = { {20, -20}, {0, 20}, {-20, -20} };
    for (int expected = 0; expected < 3; ++expected)
    {
        BOOST_REQUIRE(layer.selectStationAt(c));
        BOOST_CHECK_EQUAL(layer.getTransportFromSelection(c + offsets[expected]), expected);
    }

    BOOST_CHECK_NO_THROW(layer.draw(target));
}
