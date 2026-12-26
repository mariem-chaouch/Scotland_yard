#include <boost/test/unit_test.hpp>

#include "../../src/client/render/Scene.h"
#include "../../src/client/render/BoardLayer.h"

#include "../../src/shared/state/GameState.h"
#include "render/GameOverlayLayer.h"

#include <set>

using namespace render;
using namespace state;

namespace {
    // Dessine l'écran de fin correspondant à l'état donné
    sf::Image drawGameOver(const GameState& gameState)
    {
        GameOverlayLayer overlay(gameState);
        overlay.init();
        overlay.showGameOver();

        sf::RenderTexture target;
        BOOST_REQUIRE(target.create(1920, 1080));
        target.clear();
        overlay.draw(target);
        target.display();
        return target.getTexture().copyToImage();
    }

    bool differentImages(const sf::Image& a, const sf::Image& b)
    {
        const auto byteCount = a.getSize().x * a.getSize().y * 4;
        return !std::equal(a.getPixelsPtr(), a.getPixelsPtr() + byteCount, b.getPixelsPtr());
    }
}

BOOST_AUTO_TEST_CASE(TestGameOverlayDetectiveCapturesMrX)
{
    GameState gameState;
    const auto mrXWins = drawGameOver(gameState);      // personne n'a gagné : message par défaut

    gameState.setTurn(1);
    gameState.getPlayers()[0]->setCurrentStationId(100);
    gameState.getPlayers()[1]->setCurrentStationId(100);
    gameState.setStationTaken(100, true);

    BOOST_REQUIRE(engine::Rules::getWinner(gameState) == engine::DETECTIVES);
    BOOST_REQUIRE_EQUAL(engine::Rules::getCapturer(gameState), 1);
    BOOST_CHECK(differentImages(mrXWins, drawGameOver(gameState)));
}

BOOST_AUTO_TEST_CASE(TestGameOverlayMrXTrapped)
{
    GameState gameState;
    const auto mrXWins = drawGameOver(gameState);

    gameState.setTurn(1);
    const auto players = gameState.getPlayers();
    players[0]->setCurrentStationId(1);

    // Un détective sur chaque station voisine de Mister X (sans doublons)
    const auto neighbors = gameState.getBoard().getNeighbors(1);
    const std::set<int> stations(neighbors.begin(), neighbors.end());
    BOOST_REQUIRE_LT(stations.size(), players.size());

    std::size_t detective = 1;
    for (int station : stations) {
        players[detective++]->setCurrentStationId(station);
        gameState.setStationTaken(station, true);
    }

    BOOST_REQUIRE(engine::Rules::getWinner(gameState) == engine::DETECTIVES);
    BOOST_REQUIRE_EQUAL(engine::Rules::getCapturer(gameState), -1);
    BOOST_CHECK(differentImages(mrXWins, drawGameOver(gameState)));
}

BOOST_AUTO_TEST_CASE(TestGameOverlayStartsHiddenAfterPreviousGame)
{
    GameState gameState;
    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));

    // Le bouton est centré à l'écran, 40 px plus bas (hauteur 80)
    const sf::Vector2f buttonCenter(960.f, 620.f);

    {
        GameOverlayLayer first(gameState);
        first.init();
        first.showTurnTransition("Detective 1");
        first.draw(target);
        BOOST_REQUIRE(first.isButtonClicked(buttonCenter));
    }

    GameOverlayLayer second(gameState);
    second.init();
    second.draw(target);
    BOOST_CHECK(!second.isButtonClicked(buttonCenter));
}

BOOST_AUTO_TEST_CASE(TestGameOverlayHiddenDrawsNothing)
{
    GameState gameState;
    GameOverlayLayer overlay(gameState);
    overlay.init();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));
    target.clear(sf::Color::Magenta);
    overlay.draw(target);
    target.display();

    BOOST_CHECK(target.getTexture().copyToImage().getPixel(10, 10) == sf::Color::Magenta);
    BOOST_CHECK(!overlay.isButtonClicked({960.f, 620.f}));
}

BOOST_AUTO_TEST_CASE(TestGameOverlayTurnTransition)
{
    GameState gameState;
    GameOverlayLayer overlay(gameState);
    overlay.init();
    overlay.showTurnTransition("Detective 1");

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));
    target.clear(sf::Color::Magenta);
    overlay.draw(target);
    target.display();

    // Le voile couvre l'écran
    BOOST_CHECK(target.getTexture().copyToImage().getPixel(10, 10) != sf::Color::Magenta);
    BOOST_CHECK(overlay.isButtonClicked({960.f, 620.f}));
    BOOST_CHECK(!overlay.isButtonClicked({10.f, 10.f}));

    overlay.hide();
    BOOST_CHECK(!overlay.isButtonClicked({960.f, 620.f}));
}

BOOST_AUTO_TEST_CASE(TestGameOverlayGameOverButtonIsLower)
{
    GameState gameState;
    GameOverlayLayer overlay(gameState);
    overlay.init();
    overlay.showGameOver();

    sf::RenderTexture target;
    BOOST_REQUIRE(target.create(1920, 1080));
    overlay.draw(target);

    // centerY = 0.65 * 1080 = 702 : bouton entre y = 742 et 822
    BOOST_CHECK(overlay.isButtonClicked({960.f, 782.f}));
    BOOST_CHECK(!overlay.isButtonClicked({960.f, 620.f}));
}
