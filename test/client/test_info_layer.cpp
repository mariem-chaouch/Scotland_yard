#include <boost/test/unit_test.hpp>
#include <SFML/Graphics.hpp>
#include <algorithm>

#include "state.h"
#include "../../src/client/render/InfoLayer.h"

using namespace render;
using namespace state;

// Access protected attributes for testing
class TestableInfoLayer : public InfoLayer
{
public:
    explicit TestableInfoLayer(const GameState& gameState)
        : InfoLayer(gameState)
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
};

BOOST_AUTO_TEST_CASE(TestInfoLayerConstruction)
{
    GameState gameState;
    TestableInfoLayer layer(gameState);

    BOOST_CHECK_EQUAL(layer.getSpriteCount(), 0);
    BOOST_CHECK_EQUAL(layer.getTextureCount(), 0);
}

BOOST_AUTO_TEST_CASE(TestInfoLayerInitialization)
{
    GameState gameState;
    TestableInfoLayer layer(gameState);

    BOOST_REQUIRE_NO_THROW(layer.init());

    BOOST_CHECK_EQUAL(layer.getTextureCount(), 10);
    BOOST_CHECK_GE(layer.getSpriteCount(), 24);
}

BOOST_AUTO_TEST_CASE(TestInfoLayerUpdateBeforeInitialization)
{
    GameState gameState;
    TestableInfoLayer layer(gameState);

    BOOST_CHECK_NO_THROW(layer.update());

    BOOST_CHECK_EQUAL(layer.getSpriteCount(), 0);
}

BOOST_AUTO_TEST_CASE(TestInfoLayerDraw)
{
    GameState gameState;
    InfoLayer layer(gameState);

    BOOST_REQUIRE_NO_THROW(layer.init());

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));

    target.clear(sf::Color::Magenta);

    BOOST_CHECK_NO_THROW(layer.draw(target));

    target.display();

    const auto image = target.getTexture().copyToImage();

    // Check round panel background
    BOOST_CHECK(
        image.getPixel(310, 110) ==
        sf::Color(18, 36, 56)
    );

    // Check bottom history panel
    BOOST_CHECK(
        image.getPixel(10, 1060) ==
        sf::Color::Black
    );
}

BOOST_AUTO_TEST_CASE(TestInfoLayerDrawMultipleFrames)
{
    GameState gameState;
    InfoLayer layer(gameState);

    layer.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));

    for (int i = 0; i < 3; ++i)
    {
        target.clear();

        BOOST_CHECK_NO_THROW(layer.draw(target));

        target.display();
    }
}

BOOST_AUTO_TEST_CASE(TestInfoLayerRepeatedUpdate)
{
    GameState gameState;
    TestableInfoLayer layer(gameState);

    layer.init();

    const auto initialSpriteCount = layer.getSpriteCount();
    const auto initialTextureCount = layer.getTextureCount();

    for (int i = 0; i < 5; ++i)
    {
        layer.update();

        BOOST_CHECK_EQUAL(
            layer.getSpriteCount(),
            initialSpriteCount
        );

        BOOST_CHECK_EQUAL(
            layer.getTextureCount(),
            initialTextureCount
        );
    }
}

BOOST_AUTO_TEST_CASE(TestInfoLayerDisplaysAllPlayersTickets)
{
    GameState gameState;
    TestableInfoLayer layer(gameState);

    layer.init();

    // Mr X's history
    std::size_t expectedSprites = 24;

    for (auto* player : gameState.getPlayers())
    {
        if (!player)
            continue;

        if (dynamic_cast<MrX*>(player))
        {
            // Black ticket
            if (player->getNbOfTickets(Ticket::BlackTicket) != -1)
            {
                ++expectedSprites;
            }

            // Double move ticket
            ++expectedSprites;
        }
        else
        {
            // Detective tickets: Taxi, Bus and Train
            for (int i = 0; i < 3; ++i)
            {
                if (player->getNbOfTickets(
                        static_cast<Ticket>(i)) != -1)
                {
                    ++expectedSprites;
                }
            }
        }
    }

    BOOST_CHECK_EQUAL(
        layer.getSpriteCount(),
        expectedSprites
    );
}
BOOST_AUTO_TEST_CASE(TestInfoLayerCurrentPlayerHighlight)
{
    GameState gameState;
    InfoLayer layer(gameState);

    const auto players = gameState.getPlayers();

    BOOST_REQUIRE_GE(players.size(), 2);

    layer.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));

    gameState.setCurrentPlayer(players[0]);
    layer.update();

    target.clear();
    layer.draw(target);
    target.display();

    const auto firstImage =
        target.getTexture().copyToImage();

    BOOST_CHECK(
        firstImage.getPixel(310, 280) ==
        sf::Color(35, 52, 73)
    );

    BOOST_CHECK(
        firstImage.getPixel(310, 390) ==
        sf::Color(18, 36, 56)
    );

    gameState.setCurrentPlayer(players[1]);
    layer.update();

    target.clear();
    layer.draw(target);
    target.display();

    const auto secondImage =
        target.getTexture().copyToImage();

    BOOST_CHECK(
        secondImage.getPixel(310, 280) ==
        sf::Color(18, 36, 56)
    );

    BOOST_CHECK(
        secondImage.getPixel(310, 390) ==
        sf::Color(35, 52, 73)
    );
}

BOOST_AUTO_TEST_CASE(TestInfoLayerRoundChange)
{
    GameState gameState;
    InfoLayer layer(gameState);

    layer.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));

    gameState.setTurn(1);

    target.clear();
    layer.draw(target);
    target.display();

    const auto firstImage =
        target.getTexture().copyToImage();

    gameState.setTurn(2);

    target.clear();
    layer.draw(target);
    target.display();

    const auto secondImage =
        target.getTexture().copyToImage();

    bool roundChanged = false;

    for (unsigned int y = 30; y < 70; ++y)
    {
        for (unsigned int x = 35; x < 300; ++x)
        {
            if (firstImage.getPixel(x, y) !=
                secondImage.getPixel(x, y))
            {
                roundChanged = true;
            }
        }
    }

    BOOST_CHECK(roundChanged);
}

BOOST_AUTO_TEST_CASE(TestInfoLayerObserverTicketUpdate)
{
    GameState gameState;
    InfoLayer layer(gameState);

    const auto players = gameState.getPlayers();

    BOOST_REQUIRE_GE(players.size(), 2);

    auto* detective = players[1];

    BOOST_REQUIRE(detective != nullptr);

    gameState.setCurrentPlayer(detective);

    layer.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));

    target.clear();
    layer.draw(target);
    target.display();

    const auto beforeImage =
        target.getTexture().copyToImage();

    const int before =
        detective->getNbOfTickets(Ticket::TaxiTicket);

    BOOST_REQUIRE_GT(before, 0);

    gameState.addObserver(&layer);

    detective->useTransportTicket(Ticket::TaxiTicket);

    // Trigger observer notification
    gameState.setCurrentPlayer(detective);

    gameState.removeObserver(&layer);

    BOOST_CHECK_EQUAL(
        detective->getNbOfTickets(Ticket::TaxiTicket),
        before - 1
    );

    target.clear();
    layer.draw(target);
    target.display();

    const auto afterImage =
        target.getTexture().copyToImage();

    bool counterChanged = false;

    // Second player's taxi counter
    for (unsigned int y = 352; y < 380; ++y)
    {
        for (unsigned int x = 69; x < 105; ++x)
        {
            if (beforeImage.getPixel(x, y) !=
                afterImage.getPixel(x, y))
            {
                counterChanged = true;
            }
        }
    }

    BOOST_CHECK(counterChanged);
}
BOOST_AUTO_TEST_CASE(TestInfoLayerDoubleMoveButtonRect)
{
    GameState gameState;
    InfoLayer layer(gameState);

    const auto rect = layer.getDoubleMoveButtonRect();

    BOOST_CHECK_EQUAL(rect.left, 35.f);
    BOOST_CHECK_EQUAL(rect.width, 370.f);
    BOOST_CHECK_EQUAL(rect.height, 36.f);

    int nbPlayers = 0;

    for (auto* player : gameState.getPlayers())
    {
        if (player)
            ++nbPlayers;
    }

    BOOST_CHECK_EQUAL(
        rect.top,
        248.f + nbPlayers * 110.f
    );
}
BOOST_AUTO_TEST_CASE(TestInfoLayerDoubleMoveButtonClick)
{
    GameState gameState;
    InfoLayer layer(gameState);

    const auto players = gameState.getPlayers();

    BOOST_REQUIRE(!players.empty());

    auto* mrx = dynamic_cast<MrX*>(players[0]);

    BOOST_REQUIRE(mrx != nullptr);
    BOOST_REQUIRE(mrx->hasDoubleTicket());

    gameState.setCurrentPlayer(mrx);

    const auto rect = layer.getDoubleMoveButtonRect();

    const sf::Vector2f center(
        rect.left + rect.width / 2.f,
        rect.top + rect.height / 2.f
    );

    BOOST_CHECK(layer.isDoubleMoveButtonClicked(center));

    BOOST_CHECK(
        !layer.isDoubleMoveButtonClicked({0.f, 0.f})
    );
}
BOOST_AUTO_TEST_CASE(TestInfoLayerDoubleMoveButtonDetective)
{
    GameState gameState;
    InfoLayer layer(gameState);

    const auto players = gameState.getPlayers();

    BOOST_REQUIRE_GE(players.size(), 2);

    gameState.setCurrentPlayer(players[1]);

    const auto rect = layer.getDoubleMoveButtonRect();

    const sf::Vector2f center(
        rect.left + rect.width / 2.f,
        rect.top + rect.height / 2.f
    );

    BOOST_CHECK(
        !layer.isDoubleMoveButtonClicked(center)
    );
}
BOOST_AUTO_TEST_CASE(TestInfoLayerDoubleMoveInProgress)
{
    GameState gameState;
    InfoLayer layer(gameState);

    const auto players = gameState.getPlayers();

    BOOST_REQUIRE(!players.empty());
    BOOST_REQUIRE(dynamic_cast<MrX*>(players[0]) != nullptr);

    gameState.setCurrentPlayer(players[0]);

    layer.init();

    layer.setDoubleMoveMessage("Select second destination");

    sf::RenderTexture target;

    BOOST_REQUIRE(target.create(1920, 1080));

    target.clear();

    BOOST_CHECK_NO_THROW(layer.draw(target));

    target.display();

    const auto rect = layer.getDoubleMoveButtonRect();

    const sf::Vector2f center(
        rect.left + rect.width / 2.f,
        rect.top + rect.height / 2.f
    );

    BOOST_CHECK(layer.isDoubleMoveButtonClicked(center));

    layer.setDoubleMoveMessage("");

    BOOST_CHECK_NO_THROW(layer.draw(target));
}
