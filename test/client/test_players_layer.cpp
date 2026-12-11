#include <boost/test/unit_test.hpp>

#include "../../src/client/render/PlayersLayer.h"
#include "../../src/client/render/BoardLayer.h"
#include "../../src/shared/state/GameState.h"

using namespace render;
using namespace state;

class TestablePlayersLayer : public PlayersLayer
{
public:
    using PlayersLayer::PlayersLayer;

    int updateCount = 0;

    explicit TestablePlayersLayer(const GameState& gameState,  const BoardLayer&  boardLayer)
        : PlayersLayer(gameState, boardLayer)
    {
    }

    std::size_t getSpriteCount() const
    {
        return sprites.size();
    }

    std::size_t getTextureCount() const
    {
        return textures.size();
    }

    void update() override
    {
        ++updateCount;
    }
};

static sf::Vector2u getStationScreenPosition(const BoardLayer& boardLayer, const GameState& gameState, int id)
{
    const auto bounds = boardLayer.getMapBounds();
    const auto position = gameState.getBoard().getStation(id).getPosition();

    return {
        static_cast<unsigned>(bounds.left + position.x * bounds.width),
        static_cast<unsigned>(bounds.top + position.y * bounds.height)
    };
}

static bool containsColor(
    const sf::Image& image,
    sf::Vector2u center,
    sf::Color expected,
    unsigned int radius = 22
)
{
    unsigned int centerX = center.x;
    unsigned int centerY = center.y;
    const int minX = std::max(0, static_cast<int>(centerX) - static_cast<int>(radius));
    const int minY = std::max(0, static_cast<int>(centerY) - static_cast<int>(radius));

    const int maxX = std::min(static_cast<int>(image.getSize().x) - 1,
                              static_cast<int>(centerX) + static_cast<int>(radius));

    const int maxY = std::min(static_cast<int>(image.getSize().y) - 1,
                              static_cast<int>(centerY) + static_cast<int>(radius));

    for (int y = minY; y <= maxY; ++y)
    {
        for (int x = minX; x <= maxX; ++x)
        {
            sf::Color color = image.getPixel(x, y);

            /*std::cout //<< "Pixel (" << x << ", " << y << ") = RGBA("
                      << "("
                      << (int)color.r << ", "
                      << (int)color.g << ", "
                      << (int)color.b << ", "
                      << (int)color.a << ")   ";*/

            /*if (color == expected)
                std::cout << ".";
            else std::cout << " ";*/
            if (color == expected)
                return true;
        }
        //std::cout << std::endl;
    }

    return false;
}

BOOST_AUTO_TEST_CASE(TestPlayersLayerInitialization)
{
     GameState gameState;

    BoardLayer boardLayer(gameState);

    TestablePlayersLayer playersLayer(gameState, boardLayer);

    BOOST_CHECK_NO_THROW(playersLayer.init());

     //check for 5 Player textures for the 5 colors
    BOOST_CHECK_EQUAL(playersLayer.getTextureCount(), 5);
    BOOST_CHECK_EQUAL(playersLayer.getSpriteCount(), 5);
}

BOOST_AUTO_TEST_CASE(TestPlayersLayerDrawsUnknownDetectiveColor)
{
    GameState gameState;
    BoardLayer boardLayer(gameState);
    boardLayer.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(640, 480));
    boardLayer.draw(target);

    const auto players = gameState.getPlayers();
    BOOST_REQUIRE_GE(players.size(), 2);
    players[1]->setCurrentStationId(1);
    players[1]->setColor("purple");

    PlayersLayer playersLayer(gameState, boardLayer);
    target.clear(sf::Color::Magenta);
    playersLayer.init();
    playersLayer.draw(target);
    target.display();
    const auto image = target.getTexture().copyToImage();

    BOOST_CHECK(containsColor(image, getStationScreenPosition(boardLayer, gameState, 1), sf::Color::White));
}

BOOST_AUTO_TEST_CASE(TestPlayersLayerObserverNotification)
{
    GameState gameState;

    BoardLayer boardLayer(gameState);

    TestablePlayersLayer playersLayer(gameState, boardLayer);

    const auto players = gameState.getPlayers();

    BOOST_REQUIRE_GE(players.size(), 2);

    gameState.addObserver(&playersLayer);

    BOOST_CHECK_NO_THROW(gameState.setCurrentPlayer(players[1]) );

    BOOST_CHECK_EQUAL(playersLayer.updateCount, 1);

    gameState.removeObserver(&playersLayer);

    BOOST_CHECK(gameState.getCurrentPlayer() == players[1]);

    gameState.setCurrentPlayer(players[0]);

    BOOST_CHECK_EQUAL(playersLayer.updateCount, 1);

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

    target.clear(sf::Color::Magenta);

    playersLayer.init();
    playersLayer.drawPawn(
        target,
        100,
        sf::Color::Blue
    );

    target.display();

    const auto image = target.getTexture().copyToImage();

    BOOST_CHECK(containsColor(image, getStationScreenPosition(boardLayer, gameState, 100), sf::Color::Blue));
}
