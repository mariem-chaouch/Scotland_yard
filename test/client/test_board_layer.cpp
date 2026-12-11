#include <boost/test/unit_test.hpp>

#include <algorithm>

#include "../../src/client/render/BoardLayer.h"
#include "../../src/shared/state/Board.h"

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
    BoardLayer boardLayer(gameState);
    boardLayer.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));
    const auto byteCount = target.getSize().x * target.getSize().y * 4;

    const auto drawBoard = [&] {
    target.clear(sf::Color::Black);
    boardLayer.draw(target);
    boardLayer.drawSelection(target);
    target.display();
    return target.getTexture().copyToImage();
    };

    const auto withoutSelection = drawBoard();
    const auto pixelDataWithout = withoutSelection.getPixelsPtr();

    const auto bounds = boardLayer.getMapBounds();
    BOOST_REQUIRE_GT(bounds.width, 0.f);
    BOOST_REQUIRE_GT(bounds.height, 0.f);
    const auto station = gameState.getBoard().getStation(100).getPosition();
    BOOST_REQUIRE(boardLayer.selectStationAt({
    bounds.left + station.x * bounds.width,
    bounds.top + station.y * bounds.height
    }));
    const auto withSelection = drawBoard();
    const auto pixelDataWith = withSelection.getPixelsPtr();
    BOOST_CHECK(!std::equal(pixelDataWithout, pixelDataWithout + byteCount, pixelDataWith));

    BOOST_REQUIRE(!boardLayer.selectStationAt({bounds.left - 100.f, bounds.top - 100.f}));
    const auto afterOutsideClick = drawBoard();
    const auto pixelDataOutClick = afterOutsideClick.getPixelsPtr();
    BOOST_CHECK(std::equal(pixelDataWithout, pixelDataWithout + byteCount, pixelDataOutClick));
}

BOOST_AUTO_TEST_CASE(TestBoardLayerSkipsEmptyMapTexture)
{
    class BoardLayerWithEmptyMap : public BoardLayer
    {
    public:
    explicit BoardLayerWithEmptyMap(const GameState& gameState) : BoardLayer(gameState)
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
    BoardLayer boardLayer(gameState);

    boardLayer.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));

    boardLayer.draw(target);

    const auto bounds = boardLayer.getMapBounds();

    const auto position =
        gameState.getBoard().getStation(100).getPosition();

    const sf::Vector2f center(
        bounds.left + position.x * bounds.width,
        bounds.top + position.y * bounds.height
    );

    // First sector
    BOOST_REQUIRE(boardLayer.selectStationAt(center));

    BOOST_CHECK_EQUAL(
        boardLayer.getTransportFromSelection({
            center.x + 30.f,
            center.y - 30.f
        }),
        0
    );

    // Selection must disappear
    BOOST_CHECK_EQUAL(
        boardLayer.getTransportFromSelection(center),
        -1
    );

    // Second sector
    BOOST_REQUIRE(boardLayer.selectStationAt(center));

    BOOST_CHECK_EQUAL(
        boardLayer.getTransportFromSelection({
            center.x + 30.f,
            center.y + 30.f
        }),
        1
    );

    // Third sector
    BOOST_REQUIRE(boardLayer.selectStationAt(center));

    BOOST_CHECK_EQUAL(
        boardLayer.getTransportFromSelection({
            center.x - 30.f,
            center.y + 30.f
        }),
        2
    );

    // forth sector
    BOOST_REQUIRE(boardLayer.selectStationAt(center));

    BOOST_CHECK_EQUAL(
        boardLayer.getTransportFromSelection({
            center.x - 30.f,
            center.y - 30.f
        }),
        3
    );
}
