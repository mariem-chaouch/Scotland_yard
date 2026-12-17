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

BOOST_AUTO_TEST_CASE(TestBoardLayerTicketSelectionMrX)
{
    GameState gameState;                 // Mister X est le joueur courant
    BoardLayer boardLayer(gameState);
    boardLayer.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));
    boardLayer.draw(target);

    const auto bounds = boardLayer.getMapBounds();
    const auto position = gameState.getBoard().getStation(100).getPosition();
    const sf::Vector2f center(bounds.left + position.x * bounds.width,
                              bounds.top + position.y * bounds.height);

    // Clic hors de la roue sans sélection : rien
    BOOST_CHECK(!boardLayer.getTicketFromSelection(center).has_value());

    // Secteur 0 : haut-droite
    BOOST_REQUIRE(boardLayer.selectStationAt(center));
    auto ticket = boardLayer.getTicketFromSelection({center.x + 30.f, center.y - 30.f});
    BOOST_REQUIRE(ticket.has_value());
    BOOST_CHECK(*ticket == TaxiTicket);

    // La roue disparaît après le choix
    BOOST_CHECK(!boardLayer.getTicketFromSelection(center).has_value());

    // Secteur 1 : bas-droite
    BOOST_REQUIRE(boardLayer.selectStationAt(center));
    ticket = boardLayer.getTicketFromSelection({center.x + 30.f, center.y + 30.f});
    BOOST_REQUIRE(ticket.has_value());
    BOOST_CHECK(*ticket == BlackTicket);

    // Secteur 2 : bas-gauche
    BOOST_REQUIRE(boardLayer.selectStationAt(center));
    ticket = boardLayer.getTicketFromSelection({center.x - 30.f, center.y + 30.f});
    BOOST_REQUIRE(ticket.has_value());
    BOOST_CHECK(*ticket == TrainTicket);

    // Secteur 3 : haut-gauche
    BOOST_REQUIRE(boardLayer.selectStationAt(center));
    ticket = boardLayer.getTicketFromSelection({center.x - 30.f, center.y - 30.f});
    BOOST_REQUIRE(ticket.has_value());
    BOOST_CHECK(*ticket == BusTicket);
}

BOOST_AUTO_TEST_CASE(TestBoardLayerTicketSelectionOutsideWheel)
{
    GameState gameState;
    BoardLayer boardLayer(gameState);
    boardLayer.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));
    boardLayer.draw(target);

    const auto bounds = boardLayer.getMapBounds();
    const auto position = gameState.getBoard().getStation(100).getPosition();
    const sf::Vector2f center(bounds.left + position.x * bounds.width,
                              bounds.top + position.y * bounds.height);

    BOOST_REQUIRE(boardLayer.selectStationAt(center));
    BOOST_CHECK(!boardLayer.getTicketFromSelection({center.x + 200.f, center.y}).has_value());
    
    BOOST_CHECK(boardLayer.getTicketFromSelection({center.x + 30.f, center.y - 30.f}).has_value());
}

BOOST_AUTO_TEST_CASE(TestBoardLayerTicketSelectionDetective)
{
    GameState gameState;
    gameState.setCurrentPlayer(gameState.getPlayers()[1]);   // un détective
    BoardLayer boardLayer(gameState);
    boardLayer.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));
    boardLayer.draw(target);

    const auto bounds = boardLayer.getMapBounds();
    const auto position = gameState.getBoard().getStation(100).getPosition();
    const sf::Vector2f center(bounds.left + position.x * bounds.width,
                              bounds.top + position.y * bounds.height);

    // Roue à 3 secteurs de 120° : Taxi (0-120°), Train (120-240°), Bus (240-360°)
    // 0° = haut, sens horaire.
    struct Case { sf::Vector2f offset; Ticket expected; };
    const Case cases[] = {
        {{ 30.f, -10.f}, TaxiTicket},    // ~70°  : secteur 0
        {{  0.f,  30.f}, TrainTicket},   // 180°  : secteur 1
        {{-30.f, -10.f}, BusTicket},     // ~290° : secteur 2
    };
    for (const auto& c : cases) {
        BOOST_REQUIRE(boardLayer.selectStationAt(center));
        const auto ticket = boardLayer.getTicketFromSelection(center + c.offset);
        BOOST_REQUIRE(ticket.has_value());
        BOOST_CHECK(*ticket == c.expected);
    }
}

BOOST_AUTO_TEST_CASE(TestBoardLayerDrawsDetectiveSelection)
{
    GameState gameState;
    gameState.setCurrentPlayer(gameState.getPlayers()[1]);   // un détective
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
    const auto station = gameState.getBoard().getStation(100).getPosition();
    BOOST_REQUIRE(boardLayer.selectStationAt({
        bounds.left + station.x * bounds.width,
        bounds.top + station.y * bounds.height
    }));

    const auto withSelection = drawBoard();
    const auto pixelDataWith = withSelection.getPixelsPtr();
    BOOST_CHECK(!std::equal(pixelDataWithout, pixelDataWithout + byteCount, pixelDataWith));
}

BOOST_AUTO_TEST_CASE(TestBoardLayerSelectedStationId)
{
    GameState gameState;
    BoardLayer boardLayer(gameState);
    boardLayer.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));
    boardLayer.draw(target);

    const auto bounds = boardLayer.getMapBounds();
    const auto position = gameState.getBoard().getStation(100).getPosition();

    BOOST_CHECK_EQUAL(boardLayer.getSelectedStationId(), -1);

    BOOST_REQUIRE(boardLayer.selectStationAt({
        bounds.left + position.x * bounds.width,
        bounds.top + position.y * bounds.height
    }));
    BOOST_CHECK_EQUAL(boardLayer.getSelectedStationId(), 100);

    BOOST_REQUIRE(!boardLayer.selectStationAt({bounds.left - 100.f, bounds.top - 100.f}));
    BOOST_CHECK_EQUAL(boardLayer.getSelectedStationId(), -1);
}

BOOST_AUTO_TEST_CASE(TestBoardLayerOutsideClickCancelsTicketChoice)
{
    GameState gameState;
    BoardLayer boardLayer(gameState);
    boardLayer.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));
    boardLayer.draw(target);

    const auto bounds = boardLayer.getMapBounds();
    const auto position = gameState.getBoard().getStation(100).getPosition();
    const sf::Vector2f center(bounds.left + position.x * bounds.width,
                              bounds.top + position.y * bounds.height);

    BOOST_REQUIRE(boardLayer.selectStationAt(center));
    BOOST_REQUIRE(!boardLayer.selectStationAt({bounds.left - 100.f, bounds.top - 100.f}));

    // La roue est fermée : un clic à son ancien emplacement ne choisit rien
    BOOST_CHECK(!boardLayer.getTicketFromSelection({center.x + 30.f, center.y - 30.f}).has_value());
}
