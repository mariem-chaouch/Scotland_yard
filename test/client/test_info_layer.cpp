#include <boost/test/unit_test.hpp>
#include <SFML/Graphics.hpp>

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

    for (int i = 0; i < 5; ++i)
    {
        layer.update();

        BOOST_CHECK_EQUAL(
            layer.getSpriteCount(),
            initialSpriteCount
        );
    }

    const auto initialTextureCount = layer.getTextureCount();

    for (int i = 0; i < 5; ++i)
    {
        layer.update();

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

    std::size_t expectedSprites = 24;

    for (auto* player : gameState.getPlayers())
    {
        if (!player)
            continue;

        const bool isMrX = dynamic_cast<MrX*>(player);
        for (int ticket = 0; ticket < 4; ++ticket)
        {
            if (ticket == BlackTicket && !isMrX)
                continue;

            auto nbTicket = player->getNbOfTickets(static_cast<Ticket>(ticket));
            if (nbTicket == -1 || (isMrX && ticket != BlackTicket))
                continue;
                //std::cout<<player->getColor() << "\t" << player->getNbOfTickets(static_cast<Ticket>(i)) << "\t";
            ++expectedSprites;
        }

        if (isMrX)
            ++expectedSprites;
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

BOOST_AUTO_TEST_CASE(TestInfoLayerDoubleMoveButton)
{
    GameState gameState;
    InfoLayer layer(gameState);
    const sf::Vector2f onButton(100.f, 825.f);   // 5 joueurs : bouton entre y = 810 et 840

    BOOST_CHECK(layer.isDoubleMoveButtonClicked(onButton));
    BOOST_CHECK(!layer.isDoubleMoveButtonClicked({100.f, 700.f}));

    gameState.setCurrentPlayer(gameState.getPlayers()[1]);   // un détective
    BOOST_CHECK(!layer.isDoubleMoveButtonClicked(onButton));
}

BOOST_AUTO_TEST_CASE(TestInfoLayerMoveMessage)
{
    GameState gameState;
    InfoLayer layer(gameState);
    layer.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));
    layer.setMoveMessage("Test");
    target.clear();
    layer.draw(target);
    target.display();

    BOOST_CHECK(target.getTexture().copyToImage().getPixel(360, 860) == sf::Color(60, 20, 20));
}

BOOST_AUTO_TEST_CASE(TestInfoLayerHistoryMarkers)
{
    GameState gameState;
    InfoLayer layer(gameState);
    layer.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));
    target.clear();
    layer.draw(target);
    target.display();
    const auto image = target.getTexture().copyToImage();

    bool victoryFrame = false;
    for (unsigned int y = 1010; y < 1080; ++y)
        for (unsigned int x = 0; x < 1920; ++x)
            if (image.getPixel(x, y) == sf::Color(60, 220, 110))
                victoryFrame = true;

    BOOST_CHECK(victoryFrame);
}