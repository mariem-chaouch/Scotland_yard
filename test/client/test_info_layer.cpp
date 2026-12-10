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

    const auto initialCount = layer.getSpriteCount();

    for (int i = 0; i < 5; ++i)
    {
        layer.update();

        BOOST_CHECK_EQUAL(
            layer.getSpriteCount(),
            initialCount
        );
    }

    BOOST_CHECK_EQUAL(layer.getTextureCount(), 10);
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

        for (int i = 0; i < 4; ++i)
        {
            if (i == Ticket::BlackTicket &&
                !dynamic_cast<MrX*>(player))
            {
                continue;
            }

            // Mister X : taxi, bus et métro sont illimités, seul le noir a un compteur
            if (dynamic_cast<MrX*>(player) && i != Ticket::BlackTicket)
                continue;

            if (player->getNbOfTickets(
                    static_cast<Ticket>(i)) != -1)
            {
                ++expectedSprites;
            }
        }

        if (dynamic_cast<MrX*>(player))
            ++expectedSprites;   // icône du compteur de doubles tickets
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

BOOST_AUTO_TEST_CASE(TestInfoLayerDoubleMoveButtonClick)
{
    GameState gameState;
    InfoLayer layer(gameState);

    const auto players = gameState.getPlayers();
    BOOST_REQUIRE_GE(players.size(), 2);

    auto* mrx = dynamic_cast<MrX*>(players[0]);
    BOOST_REQUIRE(mrx != nullptr);

    layer.init();

    const sf::FloatRect button = layer.getDoubleMoveButtonRect();
    const sf::Vector2f inside(button.left + button.width / 2.f,
                              button.top + button.height / 2.f);
    const sf::Vector2f outside(button.left - 50.f, button.top - 50.f);

    // Tour d'un détective : le bouton n'est jamais actif
    gameState.setCurrentPlayer(players[1]);
    BOOST_CHECK(!layer.isDoubleMoveButtonClicked(inside));

    // Tour de Mister X avec des doubles tickets
    gameState.setCurrentPlayer(players[0]);
    BOOST_CHECK(layer.isDoubleMoveButtonClicked(inside));
    BOOST_CHECK(!layer.isDoubleMoveButtonClicked(outside));

    // Plus de double ticket : le bouton est inactif...
    mrx->use_double_ticket();
    mrx->use_double_ticket();
    BOOST_CHECK(!layer.isDoubleMoveButtonClicked(inside));

    // ... sauf pour annuler un coup double en cours
    layer.setDoubleMoveMessage("Choose the 1st destination");
    BOOST_CHECK(layer.isDoubleMoveButtonClicked(inside));
}

BOOST_AUTO_TEST_CASE(TestInfoLayerDoubleMoveButtonDraw)
{
    GameState gameState;
    InfoLayer layer(gameState);

    const auto players = gameState.getPlayers();
    BOOST_REQUIRE_GE(players.size(), 2);

    layer.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));

    const sf::FloatRect button = layer.getDoubleMoveButtonRect();
    // Bord droit du bouton, pour éviter le texte du libellé
    const unsigned int px = static_cast<unsigned int>(button.left + button.width - 5.f);
    const unsigned int py = static_cast<unsigned int>(button.top + button.height / 2.f);

    // Tour de Mister X : bouton jaune (actif)
    gameState.setCurrentPlayer(players[0]);
    target.clear();
    layer.draw(target);
    target.display();
    BOOST_CHECK(target.getTexture().copyToImage().getPixel(px, py)
                == sf::Color(244, 197, 66));

    // Tour d'un détective : pas d'encadré, donc pas de bouton jaune
    gameState.setCurrentPlayer(players[1]);
    target.clear();
    layer.draw(target);
    target.display();
    BOOST_CHECK(target.getTexture().copyToImage().getPixel(px, py)
                != sf::Color(244, 197, 66));
}

BOOST_AUTO_TEST_CASE(TestInfoLayerMoveMessage)
{
    GameState gameState;
    InfoLayer layer(gameState);
    const auto players = gameState.getPlayers();
    BOOST_REQUIRE_GE(players.size(), 2);

    layer.init();
    gameState.setCurrentPlayer(players[1]);

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));

    const unsigned int px = 25;
    const unsigned int py = static_cast<unsigned int>(210 + players.size() * 110 + 60);

    target.clear();
    layer.draw(target);
    target.display();
    BOOST_CHECK(target.getTexture().copyToImage().getPixel(px, py) != sf::Color(60, 20, 20));

    layer.setMoveMessage("No ticket left for this transport");
    target.clear();
    layer.draw(target);
    target.display();
    BOOST_CHECK(target.getTexture().copyToImage().getPixel(px, py) == sf::Color(60, 20, 20));
}